#ifndef LOADERS_REGION_LOADER_HPP
#define LOADERS_REGION_LOADER_HPP

#include <cstdint>
#include <filesystem>

#include "Loaders/generic_loader.hpp"
#include "Readers/geospatial_region_reader.hpp"
#include "Structures/graph.hpp"

namespace geospatial {

// Loads into one Graph the tiles of a region folder (data/regions) touched by a box; the tiles are the
// files written by RegionSaver with the same geospatial region settings. Whole tiles are loaded, with their
// linked nodes (the nodes of other tiles linked to theirs): cutting exactly at the box is the work of the
// physical environment loader. A node or an edge found in several tiles is loaded once.
// Use: Graph graph = RegionLoader("data/regions", settings).load(35.52, 139.56, 35.82, 139.92);
class RegionLoader : public GenericLoader {
public:
    // Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
    RegionLoader(const std::filesystem::path& folder, const GeospatialRegionSettings& settings);

    // Returns the graph of every tile touched by the box (degrees) and of their linked nodes; a tile with no
    // file holds no data, and an edge is kept only if its two nodes are loaded. Throws if a tile file cannot be read.
    Graph load(double min_lat, double min_lon, double max_lat, double max_lon) const;

private:
    // Returns the file of the tile at (row, col): <folder>/<lat minutes>x<lon minutes>/<row>_<col>.json.gz
    std::filesystem::path tile_file(std::int64_t row, std::int64_t col) const;

    std::filesystem::path folder_;
    GeospatialRegionSettings settings_;
};

}  // namespace geospatial

#endif  // LOADERS_REGION_LOADER_HPP
