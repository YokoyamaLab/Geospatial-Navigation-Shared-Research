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

    settings.osm_file = get<std::string>("osm_file");
    if (settings.osm_file.empty()) fail("osm_file", "must name a file of data/OSM");
    if (settings.osm_file.find_first_of("/\\:") != std::string::npos) fail("osm_file", "must be a name, not a path");

    settings.min_lat = get<double>("min_lat");
    settings.min_lon = get<double>("min_lon");
    settings.max_lat = get<double>("max_lat");
    settings.max_lon = get<double>("max_lon");
    check_box(settings.min_lat, settings.min_lon, settings.max_lat, settings.max_lon);
    return settings;
}

}  // namespace geospatial
