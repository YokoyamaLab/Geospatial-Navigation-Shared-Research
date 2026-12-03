#include "Readers/geospatial_region_reader.hpp"

namespace geospatial {

// Opens `file` and checks its "script" and "version".
GeospatialRegionReader::GeospatialRegionReader(const std::filesystem::path& file)
    : GenericReader(file, "geospatial_region", 1) {}

// Returns every setting of the file, checked; throws on the first error.
GeospatialRegionSettings GeospatialRegionReader::read() {
    GeospatialRegionSettings settings;
    settings.tile_lat_minutes = get<double>("tile_lat_minutes");
    settings.tile_lon_minutes = get<double>("tile_lon_minutes");
    // From 30 seconds (about 1 km) to the whole Earth (180 x 360 degrees).
    if (settings.tile_lat_minutes < 0.5 || settings.tile_lat_minutes > 180 * 60)
        fail("tile_lat_minutes", "must be between 0.5 and 10800");
    if (settings.tile_lon_minutes < 0.5 || settings.tile_lon_minutes > 360 * 60)
        fail("tile_lon_minutes", "must be between 0.5 and 21600");
    return settings;
}

}  // namespace geospatial
