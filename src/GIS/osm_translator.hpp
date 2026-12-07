#ifndef GIS_OSM_TRANSLATOR_HPP
#define GIS_OSM_TRANSLATOR_HPP

#include "GIS/generic_translator.hpp"
#include "Structures/graph.hpp"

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

// Translator of the OSM files: adds the elements of a .pbf file to a graph.
class OsmTranslator : public GenericTranslator<Graph> {
public:
    // In: path of the .pbf file read by translate.
    explicit OsmTranslator(std::filesystem::path file);

    // In: graph. Out: the graph with the elements of the .pbf file added or updated; throws if the file is missing or unreadable.
    Graph translate(Graph graph) const override;

private:
    std::filesystem::path file_;
};

}  // namespace geospatial

#endif  // GIS_OSM_TRANSLATOR_HPP
