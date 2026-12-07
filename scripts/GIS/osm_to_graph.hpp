#ifndef SCRIPTS_GIS_OSM_TO_GRAPH_HPP
#define SCRIPTS_GIS_OSM_TO_GRAPH_HPP

#include <filesystem>

// Details: explainations/scripts/GIS/osm_to_graph.md

namespace geospatial {

// Script OSM -> Graph: reads the geospatial region query, translates the box of the .pbf it names (in <data>/OSM)
// into a Graph, then saves the Graph as tiles in <data>/regions. Prints what it did. Returns false if a tile
// cannot be written; throws if the query or the .pbf cannot be read.
// Use: main processing osm-to-graph      (asks a query of data/query/osmtograph)
bool osm_to_graph(const std::filesystem::path& data, const std::filesystem::path& query);

}  // namespace geospatial

#endif  // SCRIPTS_GIS_OSM_TO_GRAPH_HPP
