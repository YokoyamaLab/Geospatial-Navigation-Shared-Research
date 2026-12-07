#ifndef LOADERS_PHYSICAL_ENVIRONMENT_LOADER_HPP
#define LOADERS_PHYSICAL_ENVIRONMENT_LOADER_HPP

#include <filesystem>

#include "Loaders/generic_loader.hpp"
#include "Readers/geospatial_region_reader.hpp"
#include "Structures/graph.hpp"
#include "Structures/physical_environment.hpp"

namespace geospatial {

// Loads the area of a physical environment from the tiles of a region folder (data/regions): the tiles are read
// by RegionLoader into a Graph, then the Graph becomes a physical environment cut at the box, every field filled.
// The EnvironmentSelector then keeps only what the physical environment query asks for.
// Use: PhysicalEnvironment environment = PhysicalEnvironmentLoader("data/regions", region).load(35.52, 139.56, 35.82, 139.92);
class PhysicalEnvironmentLoader : public GenericLoader {
public:
    // Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
    PhysicalEnvironmentLoader(const std::filesystem::path& folder, const GeospatialRegionSettings& settings);

    // Returns the physical environment of the box (degrees), read from the tiles it touches; throws if a tile
    // file cannot be read.
    PhysicalEnvironment load(double min_lat, double min_lon, double max_lat, double max_lon) const;

    // Returns the nodes of `graph` inside the box (borders included) and the edges whose two nodes are inside,
    // every field filled; an edge takes the tags and relations of its way. Ids are those of the graph.
    static PhysicalEnvironment from_graph(const Graph& graph, double min_lat, double min_lon, double max_lat,
                                          double max_lon);

private:
    std::filesystem::path folder_;
    GeospatialRegionSettings settings_;
};

}  // namespace geospatial

#endif  // LOADERS_PHYSICAL_ENVIRONMENT_LOADER_HPP
