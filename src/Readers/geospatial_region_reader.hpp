#ifndef READERS_GEOSPATIAL_REGION_READER_HPP
#define READERS_GEOSPATIAL_REGION_READER_HPP

#include <filesystem>
#include <string>

#include "Readers/generic_reader.hpp"

namespace geospatial {

// Settings of the geospatial region query (data/query): which .pbf of data/OSM to translate, the box whose
// nodes are kept, and the size of the tiles of data/regions.
struct GeospatialRegionSettings {
    double tile_lat_minutes = 0;  // tile height in minutes of latitude (40 = JIS 1st mesh)
    double tile_lon_minutes = 0;  // tile width in minutes of longitude (60 = JIS 1st mesh)
    std::string osm_file;         // file of data/OSM, e.g. "kanto-261203.osm.pbf"
    double min_lat = 0;           // box translated, in degrees: only the nodes inside it are kept
    double min_lon = 0;
    double max_lat = 0;
    double max_lon = 0;
};

// Reads the geospatial region query ("script": "geospatial_region", "version": 1).
// Use: GeospatialRegionSettings settings = GeospatialRegionReader(file).read();
class GeospatialRegionReader : public GenericReader {
public:
    // Opens `file` and checks its "script" and "version".
    explicit GeospatialRegionReader(const std::filesystem::path& file);

    // Returns every setting of the file, checked; throws on the first error.
    GeospatialRegionSettings read();
};

}  // namespace geospatial

#endif  // READERS_GEOSPATIAL_REGION_READER_HPP
