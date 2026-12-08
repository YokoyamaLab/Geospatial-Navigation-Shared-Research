#ifndef GIS_OSM_TRANSLATOR_HPP
#define GIS_OSM_TRANSLATOR_HPP

#include "GIS/generic_translator.hpp"
#include "Structures/graph.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include <vector>

namespace osmium {
class OSMObject;
class Node;
class Way;
class Relation;
}  // namespace osmium

// Details: explainations/GIS/osm_translator.md

namespace geospatial {

using NodeIndex = std::unordered_map<std::int64_t, GeoId>;  // OSM node id -> GeoId

// Box in degrees whose nodes are kept by the translator; the default box is the whole Earth.
struct Box {
    double min_lat = -90.0;
    double min_lon = -180.0;
    double max_lat = 90.0;
    double max_lon = 180.0;
};

// In: box, point (lat, lon in degrees). Out: true if the point is inside the box, borders included.
bool in_box(const Box& box, double lat, double lon);

// In: OSM way, index. Out: true if one of the way's nodes is in the index (so in the graph).
bool has_indexed_node(const osmium::Way& way, const NodeIndex& index);

std::vector<std::int64_t> missing_neighbours(const OsmWay& way, const NodeIndex& index);

// In: OSM element. Out: its OsmData (id, tags, metadata).
OsmData to_osm_data(const osmium::OSMObject& object);

// In: two points (lat, lon in degrees). Out: great-circle distance in metres.
double haversine_m(double lat1, double lon1, double lat2, double lon2);

// In: graph. Out: OSM id -> GeoId of the OSM nodes already in it.
NodeIndex index_osm_nodes(const Graph& graph);

// In: graph, OSM node, index. Does: adds the node, or overwrites it if its id is in the index; skips it without location.
void add_osm_node(Graph& graph, const osmium::Node& node, NodeIndex& index);

// In: graph, OSM way. Does: stores the way in graph.ways, or overwrites it (its memberships kept).
void add_osm_way(Graph& graph, const osmium::Way& way);

// In: graph, OSM way id, index. Does: removes the edges of the way from the graph.
void remove_way_edges(Graph& graph, std::int64_t way_id, const NodeIndex& index);

// In: graph, OSM way id, index. Does: adds both directions of each segment whose nodes are known. Out: new edge ids.
std::vector<GeoId> add_way_edges(Graph& graph, std::int64_t way_id, const NodeIndex& index);

// In: graph, OSM relation. Does: stores the relation and its members, or overwrites them (its memberships kept).
void add_osm_relation(Graph& graph, const osmium::Relation& relation);

// In: graph, OSM relation id, index. Does: removes the relation from the OsmData.relations of its members.
void detach_memberships(Graph& graph, std::int64_t relation_id, const NodeIndex& index);

// In: graph, OSM relation id, index. Does: adds the relation to the OsmData.relations of its members.
void attach_memberships(Graph& graph, std::int64_t relation_id, const NodeIndex& index);

// One zone of an OSM file: its box, and the small files holding its elements, to translate in this order.
struct OsmZone {
    Box box;
    std::vector<std::filesystem::path> files;
};

// Sorts the elements of `file` (box only) into small files of `folder`, zone by zone: a zone gets its nodes, their
// direct neighbours, and the ways and relations holding them. Keeps about `max_bytes` in memory before writing.
std::vector<OsmZone> sort_by_zone(const std::filesystem::path& file, const Box& box, double zone_lat_minutes,
                                  double zone_lon_minutes, const std::filesystem::path& folder, std::size_t max_bytes);

// Translator of the OSM files: adds the elements of a .pbf file to a graph, only the nodes inside a box, the ways
// touching them and the nodes outside directly linked to them (every relation is kept). Without a box, the whole
// file is translated.
class OsmTranslator : public GenericTranslator<Graph> {
public:
    // In: path of the .pbf file read by translate, box whose nodes are kept (the whole Earth by default).
    explicit OsmTranslator(std::filesystem::path file, Box box = {});

    // In: graph. Out: the graph with the elements of the .pbf file added or updated; throws if the file is missing or unreadable.
    Graph translate(Graph graph) const override;

private:
    std::filesystem::path file_;
    Box box_;
};

}  // namespace geospatial

#endif  // GIS_OSM_TRANSLATOR_HPP
