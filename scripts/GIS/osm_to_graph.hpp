#ifndef SCRIPTS_GIS_OSM_TO_GRAPH_HPP
#define SCRIPTS_GIS_OSM_TO_GRAPH_HPP

#include <cstddef>
#include <filesystem>

// Details: explainations/scripts/GIS/osm_to_graph.md

namespace geospatial {

// Script OSM -> Graph: reads the geospatial region query, sorts its OSM file (in <data>/OSM) by zone, then translates
// each zone into a Graph saved as tiles in <data>/regions. `max_bytes`: memory used before writing the sorted elements.
// Returns false if a tile cannot be written; throws if the query or the OSM file cannot be read.
// Use: main osm_to_graph      (asks a query of data/query/osmtograph)
bool osm_to_graph(const std::filesystem::path& data, const std::filesystem::path& query,
                  std::size_t max_bytes = 4'000'000'000);

}  // namespace geospatial

#endif  // SCRIPTS_GIS_OSM_TO_GRAPH_HPP
