#ifndef SAVERS_REGION_SAVER_HPP
#define SAVERS_REGION_SAVER_HPP

#include <filesystem>

#include "Readers/geospatial_region_reader.hpp"
#include "Savers/generic_saver.hpp"
#include "Structures/graph.hpp"

namespace geospatial {

// Saves a Graph into the tiles of a region folder (data/regions), one compressed JSON file per tile, following the
// settings of the geospatial region reader: <folder>/<lat minutes>x<lon minutes>/<row>_<col>.json.gz, with
// row = floor(lat * 60 / tile_lat_minutes) and col = floor(lon * 60 / tile_lon_minutes).
// With 40 x 60 (JIS 1st mesh), Tokyo is 40x60/53_139.json.gz.
// A tile holds its nodes, and in "linked_nodes" a copy of the nodes of other tiles linked to them by an edge;
// an edge crossing two tiles is in both, so a tile alone keeps every connection of its nodes.
// A node outside the box of the settings is only a linked node: its own tile is not written.
// Nodes are found again by their OSM id, since graph ids restart at 0 in every graph.
// Use: bool ok = RegionSaver("data/regions", GeospatialRegionReader(json).read()).save(graph);
class RegionSaver : public GenericSaver {
public:
    // Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
    RegionSaver(const std::filesystem::path& folder, const GeospatialRegionSettings& settings);

    // Writes `graph` into the tiles of its nodes inside the box (a tile already there is replaced);
    // returns false if a node has no OSM id or a file cannot be written.
    bool save(const Graph& graph) const;

private:
    bool in_box(const Node& node) const;

    // Returns the file of the tile holding the point (lat, lon).
    std::filesystem::path tile_file(double lat, double lon) const;

    std::filesystem::path folder_;
    GeospatialRegionSettings settings_;
};

}  // namespace geospatial

#endif  // SAVERS_REGION_SAVER_HPP
