#include "Loaders/physical_environment_loader.hpp"

#include "Loaders/region_loader.hpp"
#include "progress.hpp"

namespace geospatial {

// Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
PhysicalEnvironmentLoader::PhysicalEnvironmentLoader(const std::filesystem::path& folder,
                                                     const GeospatialRegionSettings& settings)
    : folder_(folder), settings_(settings) {}

// Returns the physical environment of the box (degrees), read from the tiles it touches; throws if a tile
// file cannot be read.
PhysicalEnvironment PhysicalEnvironmentLoader::load(double min_lat, double min_lon, double max_lat,
                                                    double max_lon) const {
    const Graph graph = RegionLoader(folder_, settings_).load(min_lat, min_lon, max_lat, max_lon);
    return from_graph(graph, min_lat, min_lon, max_lat, max_lon);
}

// Returns the nodes of `graph` inside the box (borders included) and the edges whose two nodes are inside,
// every field filled; an edge takes the tags and relations of its way. Ids are those of the graph.
PhysicalEnvironment PhysicalEnvironmentLoader::from_graph(const Graph& graph, double min_lat, double min_lon,
                                                          double max_lat, double max_lon) {
    PhysicalEnvironment environment;
    for (const auto& [id, node] : graph.nodes())
        if (node.lat >= min_lat && node.lat <= max_lat && node.lon >= min_lon && node.lon <= max_lon) {
            PhysicalEnvironment::Node& copy = environment.add_node(id, node.lat, node.lon);
            copy.osm_id = node.osm.osm_id;
            copy.tags = node.osm.tags;
            copy.relations = node.osm.relations;
        }

    Progress bar("Load physical environment", graph.nodes().size());
    for (const auto& [id, node] : graph.nodes()) {
        bar.next();
        for (const Edge* edge : node.out_edges) {
            if (environment.node(id) == nullptr || environment.node(edge->target->id) == nullptr) continue;
            PhysicalEnvironment::Edge& copy = environment.add_edge(edge->id, id, edge->target->id);
            copy.length_m = edge->length_m;
            copy.osm_way_id = edge->osm_way_id;
            const OsmWay* way = graph.way_of(edge->id);
            if (way == nullptr) continue;  // edge of no way: no tags, no relations
            copy.tags = way->osm.tags;
            copy.relations = way->osm.relations;
        }
    }
    return environment;
}

}  // namespace geospatial
