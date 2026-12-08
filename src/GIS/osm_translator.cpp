#include "GIS/osm_translator.hpp"

#include <osmium/handler.hpp>
#include <osmium/index/map/flex_mem.hpp>
#include <osmium/io/any_input.hpp>
#include <osmium/io/pbf_output.hpp>
#include <osmium/osm.hpp>
#include <osmium/visitor.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <unordered_set>
#include <utility>

#include "progress.hpp"
#include "project_path.hpp"

namespace geospatial {

// In: box, point (lat, lon in degrees). Out: true if the point is inside the box, borders included.
bool in_box(const Box& box, double lat, double lon) {
    return lat >= box.min_lat && lat <= box.max_lat && lon >= box.min_lon && lon <= box.max_lon;
}

// In: OSM way, index. Out: true if one of the way's nodes is in the index (so in the graph).
bool has_indexed_node(const osmium::Way& way, const NodeIndex& index) {
    for (const osmium::NodeRef& ref : way.nodes())
        if (index.contains(ref.ref())) return true;
    return false;
}

std::vector<std::int64_t> missing_neighbours(const OsmWay& way, const NodeIndex& index) {
    std::vector<std::int64_t> missing;
    for (std::size_t i = 0; i + 1 < way.node_refs.size(); ++i) {
        const std::int64_t a = way.node_refs[i];
        const std::int64_t b = way.node_refs[i + 1];
        if (index.contains(a) && !index.contains(b)) missing.push_back(b);
        if (index.contains(b) && !index.contains(a)) missing.push_back(a);
    }
    return missing;
}

// In: OSM element. Out: its OsmData (id, tags, metadata).
OsmData to_osm_data(const osmium::OSMObject& object) {
    OsmData data;
    data.osm_id = object.id();
    for (const osmium::Tag& tag : object.tags()) data.tags.emplace(tag.key(), tag.value());
    data.meta.version = object.version();
    data.meta.changeset = object.changeset();
    data.meta.timestamp = object.timestamp().seconds_since_epoch();
    data.meta.uid = object.uid();
    data.meta.user = object.user();
    data.meta.visible = object.visible();
    return data;
}

// In: two points (lat, lon in degrees). Out: great-circle distance in metres.
double haversine_m(double lat1, double lon1, double lat2, double lon2) {
    constexpr double earth_radius_m = 6371008.8;
    constexpr double to_rad = 3.14159265358979323846 / 180.0;
    const double dlat = (lat2 - lat1) * to_rad;
    const double dlon = (lon2 - lon1) * to_rad;
    const double a = std::sin(dlat / 2) * std::sin(dlat / 2) +
                     std::cos(lat1 * to_rad) * std::cos(lat2 * to_rad) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2.0 * earth_radius_m * std::asin(std::sqrt(std::clamp(a, 0.0, 1.0)));
}

// In: graph. Out: OSM id -> GeoId of the OSM nodes already in it.
NodeIndex index_osm_nodes(const Graph& graph) {
    NodeIndex index;
    for (const auto& [id, node] : graph.nodes())
        if (node.osm.osm_id != 0) index[node.osm.osm_id] = id;
    return index;
}

// In: graph, OSM node, index. Does: adds the node, or overwrites it if its id is in the index; skips it without location.
void add_osm_node(Graph& graph, const osmium::Node& node, NodeIndex& index) {
    if (!node.location().valid()) return;
    OsmData data = to_osm_data(node);
    auto known = index.find(node.id());
    if (known == index.end()) {
        index[node.id()] = graph.add_node(node.location().lat(), node.location().lon(), std::move(data));
        return;
    }
    Node* stored = graph.node(known->second);
    stored->lat = node.location().lat();
    stored->lon = node.location().lon();
    data.relations = std::move(stored->osm.relations);
    stored->osm = std::move(data);
}

// In: graph, OSM way. Does: stores the way in graph.ways, or overwrites it (its memberships kept).
void add_osm_way(Graph& graph, const osmium::Way& way) {
    OsmWay& stored = graph.ways[way.id()];
    OsmData data = to_osm_data(way);
    data.relations = std::move(stored.osm.relations);
    stored.osm = std::move(data);
    stored.node_refs.clear();
    for (const osmium::NodeRef& ref : way.nodes()) stored.node_refs.push_back(ref.ref());
}

// In: graph, OSM way id, index. Does: removes the edges of the way from the graph.
void remove_way_edges(Graph& graph, std::int64_t way_id, const NodeIndex& index) {
    OsmWay& way = graph.ways.at(way_id);
    for (std::int64_t ref : way.node_refs) {
        auto known = index.find(ref);
        if (known == index.end()) continue;
        std::vector<GeoId> of_way;
        for (const Edge* edge : graph.node(known->second)->out_edges)
            if (edge->osm_way_id == way_id) of_way.push_back(edge->id);
        for (GeoId edge : of_way) graph.remove_edge(known->second, edge);
    }
    way.edges.clear();
}

// In: graph, OSM way id, index. Does: adds both directions of each segment whose nodes are known. Out: new edge ids.
std::vector<GeoId> add_way_edges(Graph& graph, std::int64_t way_id, const NodeIndex& index) {
    std::vector<GeoId> added;
    OsmWay& way = graph.ways.at(way_id);
    for (std::size_t i = 0; i + 1 < way.node_refs.size(); ++i) {
        auto a = index.find(way.node_refs[i]);
        auto b = index.find(way.node_refs[i + 1]);
        if (a == index.end() || b == index.end()) continue;
        const Node* na = graph.node(a->second);
        const Node* nb = graph.node(b->second);
        const double length = haversine_m(na->lat, na->lon, nb->lat, nb->lon);
        added.push_back(graph.add_edge(a->second, b->second, length, way_id));
        added.push_back(graph.add_edge(b->second, a->second, length, way_id));
    }
    way.edges.insert(way.edges.end(), added.begin(), added.end());
    return added;
}

// In: graph, OSM relation. Does: stores the relation and its members, or overwrites them (its memberships kept).
void add_osm_relation(Graph& graph, const osmium::Relation& relation) {
    OsmRelation& stored = graph.relations[relation.id()];
    OsmData data = to_osm_data(relation);
    data.relations = std::move(stored.osm.relations);
    stored.osm = std::move(data);
    stored.members.clear();
    for (const osmium::RelationMember& member : relation.members()) {
        const char type = member.type() == osmium::item_type::node  ? 'n'
                          : member.type() == osmium::item_type::way ? 'w'
                                                                    : 'r';
        stored.members.push_back(OsmMember{type, member.ref(), member.role()});
    }
}

namespace {

// In: graph, relation member, index. Out: the OsmData of the member, or nullptr if it is not in the graph.
OsmData* member_osm(Graph& graph, const OsmMember& member, const NodeIndex& index) {
    if (member.type == 'n') {
        auto it = index.find(member.ref);
        return it == index.end() ? nullptr : &graph.node(it->second)->osm;
    }
    if (member.type == 'w') {
        auto it = graph.ways.find(member.ref);
        return it == graph.ways.end() ? nullptr : &it->second.osm;
    }
    auto it = graph.relations.find(member.ref);
    return it == graph.relations.end() ? nullptr : &it->second.osm;
}

}  // namespace

// In: graph, OSM relation id, index. Does: removes the relation from the OsmData.relations of its members.
void detach_memberships(Graph& graph, std::int64_t relation_id, const NodeIndex& index) {
    for (const OsmMember& member : graph.relations.at(relation_id).members) {
        OsmData* osm = member_osm(graph, member, index);
        if (osm == nullptr) continue;
        std::erase_if(osm->relations, [&](const OsmMembership& m) { return m.relation_id == relation_id; });
    }
}

// In: graph, OSM relation id, index. Does: adds the relation to the OsmData.relations of its members.
void attach_memberships(Graph& graph, std::int64_t relation_id, const NodeIndex& index) {
    for (const OsmMember& member : graph.relations.at(relation_id).members) {
        OsmData* osm = member_osm(graph, member, index);
        if (osm != nullptr) osm->relations.push_back(OsmMembership{relation_id, member.role});
    }
}

namespace {

// Libosmium handler: nodes come first in an OSM file, so the neighbours outside the box, known once the ways are
// read, need a second read; the edges are built after it.
class Handler : public osmium::handler::Handler {
public:
    // In: graph to fill, box whose nodes are kept. Does: indexes the OSM nodes already in the graph.
    Handler(Graph& graph, Box box) : graph_(graph), box_(box), index_(index_osm_nodes(graph)) {}

    // In: node read from the file. Does: add_osm_node if the node is inside the box.
    void node(const osmium::Node& node) {
        if (node.location().valid() && in_box(box_, node.location().lat(), node.location().lon()))
            add_osm_node(graph_, node, index_);
    }

    // In: way read from the file. Does: nothing if the way is unknown and has no node in the graph (outside the
    // box); else remove_way_edges if the way is known, add_osm_way, missing_neighbours.
    void way(const osmium::Way& way) {
        const bool known = graph_.ways.count(way.id()) > 0;
        if (!known && !has_indexed_node(way, index_)) return;
        if (known) remove_way_edges(graph_, way.id(), index_);
        add_osm_way(graph_, way);
        ways_.insert(way.id());
        for (std::int64_t id : missing_neighbours(graph_.ways.at(way.id()), index_)) neighbours_.insert(id);
    }

    // In: relation read from the file. Does: detach_memberships if the relation is known, add_osm_relation.
    void relation(const osmium::Relation& relation) {
        if (graph_.relations.count(relation.id()) > 0) detach_memberships(graph_, relation.id(), index_);
        add_osm_relation(graph_, relation);
        relations_.push_back(relation.id());
    }

    void add_neighbours(const std::filesystem::path& file) {
        if (neighbours_.empty()) return;
        osmium::io::Reader reader(file.string(), osmium::osm_entity_bits::node);
        while (const osmium::memory::Buffer buffer = reader.read())
            for (const osmium::Node& node : buffer.select<osmium::Node>())
                if (neighbours_.contains(node.id())) add_osm_node(graph_, node, index_);
        reader.close();
    }

    void add_edges() {
        for (std::int64_t id : ways_) add_way_edges(graph_, id, index_);
    }

    // Does: attach_memberships for every relation read (after the read: a member can come later in the file).
    void attach_all() {
        for (std::int64_t id : relations_) attach_memberships(graph_, id, index_);
    }

private:
    Graph& graph_;
    Box box_;
    NodeIndex index_;
    std::set<std::int64_t> ways_;
    std::unordered_set<std::int64_t> neighbours_;
    std::vector<std::int64_t> relations_;
};

}  // namespace

namespace {

using ZoneId = std::uint16_t;  // 1, 2, 3...; 0: no zone
using ZoneSet = std::set<ZoneId>;
using ZoneIndex = osmium::index::map::FlexMem<osmium::unsigned_object_id_type, ZoneId>;  // 2 bytes per id on a planet

// First read of sort_by_zone: finds the zones of each element.
class ZoneFinder : public osmium::handler::Handler {
public:
    ZoneFinder(const Box& box, double lat_minutes, double lon_minutes)
        : box_(box), lat_minutes_(lat_minutes), lon_minutes_(lon_minutes) {}

    void node(const osmium::Node& node) {
        if (node.location().valid() && in_box(box_, node.location().lat(), node.location().lon()))
            nodes_.set(node.positive_id(), zone_at(node.location().lat(), node.location().lon()));
    }

    void way(const osmium::Way& way) {
        ZoneSet zones;
        std::int64_t previous = 0;
        ZoneId previous_zone = 0;
        for (const osmium::NodeRef& ref : way.nodes()) {
            const ZoneId zone = nodes_.get_noexcept(ref.positive_ref());
            if (zone != 0) zones.insert(zone);
            if (previous != 0 && zone != previous_zone) {
                if (zone != 0) neighbours_[previous].insert(zone);
                if (previous_zone != 0) neighbours_[ref.ref()].insert(previous_zone);
            }
            previous = ref.ref();
            previous_zone = zone;
        }
        if (zones.empty()) return;
        ways_.set(way.positive_id(), *zones.begin());
        if (zones.size() > 1) shared_ways_[way.id()] = zones;
    }

    void relation(const osmium::Relation& relation) {
        for (const osmium::RelationMember& member : relation.members()) {
            if (member.type() == osmium::item_type::relation) parents_.push_back({relation.id(), member.ref()});
            else relations_[relation.id()].merge(zones_of(member.type(), member.ref()));
        }
    }

    // A relation goes where its member relations go, whatever their order in the file.
    void follow_member_relations() {
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& [parent, member] : parents_) {
                ZoneSet& zones = relations_[parent];
                const std::size_t before = zones.size();
                zones.merge(zones_of(osmium::item_type::relation, member));
                if (zones.size() > before) changed = true;
            }
        }
    }

    ZoneSet zones_of(osmium::item_type type, std::int64_t id) const {
        if (type == osmium::item_type::relation) return find(relations_, id);
        const bool is_node = type == osmium::item_type::node;
        ZoneSet zones = find(is_node ? neighbours_ : shared_ways_, id);
        const ZoneId zone = (is_node ? nodes_ : ways_).get_noexcept(static_cast<osmium::unsigned_object_id_type>(id));
        if (zone != 0) zones.insert(zone);
        return zones;
    }

    void forget_nodes() { nodes_.clear(); }

    // Boxes of the zones 1, 2, 3...; a border belongs to the zone after it.
    std::vector<Box> boxes() const {
        std::vector<Box> boxes(zone_ids_.size());
        const double lowest = std::numeric_limits<double>::lowest();
        for (const auto& [place, zone] : zone_ids_) {
            const auto& [row, col] = place;
            boxes[zone - 1] = Box{std::max(box_.min_lat, row * lat_minutes_ / 60), std::max(box_.min_lon, col * lon_minutes_ / 60),
                                  std::min(box_.max_lat, std::nextafter((row + 1) * lat_minutes_ / 60, lowest)),
                                  std::min(box_.max_lon, std::nextafter((col + 1) * lon_minutes_ / 60, lowest))};
        }
        return boxes;
    }

private:
    using ZoneSets = std::unordered_map<std::int64_t, ZoneSet>;

    static ZoneSet find(const ZoneSets& sets, std::int64_t id) {
        const auto it = sets.find(id);
        return it == sets.end() ? ZoneSet{} : it->second;
    }

    ZoneId zone_at(double lat, double lon) {
        const std::pair<double, double> place{std::floor(lat * 60 / lat_minutes_), std::floor(lon * 60 / lon_minutes_)};
        const auto known = zone_ids_.find(place);
        if (known != zone_ids_.end()) return known->second;
        if (zone_ids_.size() == std::numeric_limits<ZoneId>::max()) throw std::runtime_error("sort_by_zone: too many zones");
        return zone_ids_[place] = static_cast<ZoneId>(zone_ids_.size() + 1);
    }

    Box box_;
    double lat_minutes_;
    double lon_minutes_;
    std::map<std::pair<double, double>, ZoneId> zone_ids_;  // (row, col) -> zone
    ZoneIndex nodes_;
    ZoneIndex ways_;         // first zone of each way
    ZoneSets shared_ways_;   // ways in several zones
    ZoneSets neighbours_;    // node -> other zones it is directly linked to
    ZoneSets relations_;
    std::vector<std::pair<std::int64_t, std::int64_t>> parents_;  // (relation, member relation)
};

template <typename AnyHandler>
void read_all(osmium::io::Reader& reader, AnyHandler& handler, const std::string& name) {
    Progress bar(name, reader.file_size());
    while (const osmium::memory::Buffer buffer = reader.read()) {
        osmium::apply(buffer, handler);
        bar.show(reader.offset());
    }
    bar.show(reader.file_size());
}

}  // namespace

std::vector<OsmZone> sort_by_zone(const std::filesystem::path& file, const Box& box, double zone_lat_minutes,
                                  double zone_lon_minutes, const std::filesystem::path& folder, std::size_t max_bytes) {
    ZoneFinder finder(box, zone_lat_minutes, zone_lon_minutes);
    osmium::io::Reader first_read(inside_project(file).string());
    read_all(first_read, finder, "Sort by zone, read 1/2");
    first_read.close();
    finder.follow_member_relations();

    std::vector<OsmZone> zones;
    std::vector<osmium::memory::Buffer> buffers;
    for (const Box& zone_box : finder.boxes()) {
        zones.push_back(OsmZone{zone_box, {}});
        buffers.emplace_back(1024);
    }
    std::filesystem::create_directories(inside_project(folder));
    std::size_t bytes = 0;
    const auto write_buffers = [&](std::size_t min_bytes) {
        for (std::size_t i = 0; i < zones.size(); ++i) {
            if (buffers[i].committed() == 0 || buffers[i].committed() < min_bytes) continue;
            bytes -= buffers[i].committed();
            zones[i].files.push_back(folder / (std::to_string(i) + "_" + std::to_string(zones[i].files.size()) + ".osm.pbf"));
            osmium::io::Writer writer(inside_project(zones[i].files.back()).string(), osmium::io::overwrite::allow);
            writer(std::move(buffers[i]));
            writer.close();
            buffers[i] = osmium::memory::Buffer(1024);
        }
    };

    osmium::io::Reader second_read(inside_project(file).string());
    Progress bar("Sort by zone, read 2/2", second_read.file_size());
    while (const osmium::memory::Buffer buffer = second_read.read()) {
        for (const osmium::OSMObject& object : buffer.select<osmium::OSMObject>()) {
            if (object.type() == osmium::item_type::way) finder.forget_nodes();
            for (const ZoneId zone : finder.zones_of(object.type(), object.id())) {
                osmium::memory::Buffer& target = buffers[zone - 1];
                const std::size_t before = target.committed();
                target.add_item(object);
                target.commit();
                bytes += target.committed() - before;
            }
            // The relations of a zone stay in one file: they can be members of each other.
            if (bytes > max_bytes && object.type() != osmium::item_type::relation) write_buffers(bytes / zones.size());
        }
        bar.show(second_read.offset());
    }
    bar.show(second_read.file_size());
    second_read.close();
    write_buffers(0);
    return zones;
}

// In: path of the .pbf file read by translate, box whose nodes are kept (the whole Earth by default).
OsmTranslator::OsmTranslator(std::filesystem::path file, Box box) : file_(inside_project(file)), box_(box) {}

// In: graph. Out: the graph with the elements of the .pbf file added or updated; throws if the file is missing or unreadable.
Graph OsmTranslator::translate(Graph graph) const {
    if (!std::filesystem::exists(file_)) throw std::runtime_error("OsmTranslator: no such file: " + file_.string());
    Handler handler(graph, box_);
    osmium::io::Reader reader(file_.string());
    read_all(reader, handler, "Translate OSM");
    reader.close();
    handler.add_neighbours(file_);
    handler.add_edges();
    handler.attach_all();
    return graph;
}

}  // namespace geospatial
