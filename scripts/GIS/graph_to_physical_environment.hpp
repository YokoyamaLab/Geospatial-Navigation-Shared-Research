#ifndef SCRIPTS_GIS_GRAPH_TO_PHYSICAL_ENVIRONMENT_HPP
#define SCRIPTS_GIS_GRAPH_TO_PHYSICAL_ENVIRONMENT_HPP

#include <filesystem>

// Details: explainations/scripts/GIS/graph_to_physical_environment.md

namespace geospatial {

// Script Graph -> physical environment: reads the geospatial region query (size of the tiles) and the physical
// environment query, loads the area from the tiles of <data>/regions, keeps what is asked (EnvironmentSelector)
// and saves it in <data>/area/<experiment>_<region>.json. Prints what it did. Returns false if the file cannot
// be written; throws if a query or a tile cannot be read.
// Use: main graph_to_physical_environment      (asks a query of data/query/graphtope, then of data/query/osmtograph)
bool graph_to_physical_environment(const std::filesystem::path& data, const std::filesystem::path& region_query,
                                   const std::filesystem::path& environment_query);

}  // namespace geospatial

#endif  // SCRIPTS_GIS_GRAPH_TO_PHYSICAL_ENVIRONMENT_HPP
