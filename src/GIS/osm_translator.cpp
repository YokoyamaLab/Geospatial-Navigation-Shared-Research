#include "GIS/osm_translator.hpp"

#include <osmium/handler.hpp>
#include <osmium/io/any_input.hpp>
#include <osmium/osm.hpp>
#include <osmium/visitor.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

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

// Libosmium handler: nodes come first in an OSM file, so a way's edges are built when the way is read.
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
    // box); else remove_way_edges if the way is known, add_osm_way, add_way_edges.
    void way(const osmium::Way& way) {
        const bool known = graph_.ways.count(way.id()) > 0;
        if (!known && !has_indexed_node(way, index_)) return;
        if (known) remove_way_edges(graph_, way.id(), index_);
        add_osm_way(graph_, way);
        add_way_edges(graph_, way.id(), index_);
    }

    // In: relation read from the file. Does: detach_memberships if the relation is known, add_osm_relation.
    void relation(const osmium::Relation& relation) {
        if (graph_.relations.count(relation.id()) > 0) detach_memberships(graph_, relation.id(), index_);
        add_osm_relation(graph_, relation);
        relations_.push_back(relation.id());
    }

    // Does: attach_memberships for every relation read (after the read: a member can come later in the file).
    void attach_all() {
        for (std::int64_t id : relations_) attach_memberships(graph_, id, index_);
    }

private:
    Graph& graph_;
    Box box_;
    NodeIndex index_;
    std::vector<std::int64_t> relations_;
};

}  // namespace

// In: path of the .pbf file read by translate, box whose nodes are kept (the whole Earth by default).
OsmTranslator::OsmTranslator(std::filesystem::path file, Box box) : file_(std::move(file)), box_(box) {}

// In: graph. Out: the graph with the elements of the .pbf file added or updated; throws if the file is missing or unreadable.
Graph OsmTranslator::translate(Graph graph) const {
    if (!std::filesystem::exists(file_)) throw std::runtime_error("OsmTranslator: no such file: " + file_.string());
    Handler handler(graph, box_);
    osmium::io::Reader reader(file_.string());
    osmium::apply(reader, handler);
    reader.close();
    handler.attach_all();
    return graph;
}

}  // namespace geospatial
