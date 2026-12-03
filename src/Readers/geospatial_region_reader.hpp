#ifndef READERS_GEOSPATIAL_REGION_READER_HPP
#define READERS_GEOSPATIAL_REGION_READER_HPP

#include <filesystem>

#include "Readers/generic_reader.hpp"

namespace geospatial {

// Settings of the geospatial region script: cuts the .pbf files of data/OSM into the tiles of data/regions.
// The script finds by itself which .pbf to use for each tile.
struct GeospatialRegionSettings {
    double tile_lat_minutes = 0;  // tile height in minutes of latitude (40 = JIS 1st mesh)
    double tile_lon_minutes = 0;  // tile width in minutes of longitude (60 = JIS 1st mesh)
};

// Reads the JSON of the geospatial region script ("script": "geospatial_region", "version": 1).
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
