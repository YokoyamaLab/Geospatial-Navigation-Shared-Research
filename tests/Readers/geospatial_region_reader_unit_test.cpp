// Unit test of src/Readers/geospatial_region_reader.cpp.

#include "Readers/geospatial_region_reader.hpp"
#include "Readers/write_json.hpp"
#include "test_support.hpp"

#include <stdexcept>
#include <string>

using namespace geospatial;

// Writes a geospatial region query with the tiles `tiles`, the .pbf `osm_file` and the box `box`.
static std::filesystem::path query(const std::string& name, const std::string& tiles, const std::string& osm_file,
                                   const std::string& box) {
    return write_json(name, R"({
        "script": "geospatial_region",
        "version": 1,
        )" + tiles + R"(,
        "osm_file": ")" + osm_file + R"(",
        )" + box + R"(
    })");
}

static const std::string jis = R"("tile_lat_minutes": 40, "tile_lon_minutes": 60)";
static const std::string station = R"("min_lat": 35.675, "min_lon": 139.76, "max_lat": 35.69, "max_lon": 139.775)";

// Returns true if reading `file` throws.
static bool read_throws(const std::filesystem::path& file) {
    try {
        GeospatialRegionReader(file).read();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// GeospatialRegionReader(): opens a good file; refuses a file of another script.
static void test_constructor() {
    GeospatialRegionReader reader(query("geospatial_region_open.json", jis, "kanto.osm.pbf", station));
    CHECK_THROWS(GeospatialRegionReader(write_json("geospatial_region_other.json",
                                                   R"({"script": "physical_environment", "version": 1})")),
                 std::runtime_error);
}

// read(): reads a good file; refuses a tile of 0 minutes, a tile wider than the Earth, an empty or
// missing osm_file, a box with min >= max, and a missing box key.
static void test_read() {
    const GeospatialRegionSettings settings =
        GeospatialRegionReader(query("geospatial_region_ok.json", jis, "kanto-261203.osm.pbf", station)).read();
    CHECK(settings.tile_lat_minutes == 40);
    CHECK(settings.tile_lon_minutes == 60);
    CHECK(settings.osm_file == "kanto-261203.osm.pbf");
    CHECK(settings.min_lat == 35.675 && settings.max_lat == 35.69);
    CHECK(settings.min_lon == 139.76 && settings.max_lon == 139.775);

    const std::string zero = R"("tile_lat_minutes": 0, "tile_lon_minutes": 60)";
    const std::string too_wide = R"("tile_lat_minutes": 40, "tile_lon_minutes": 30000)";
    const std::string swapped = R"("min_lat": 35.69, "min_lon": 139.76, "max_lat": 35.675, "max_lon": 139.775)";
    const std::string no_max_lon = R"("min_lat": 35.675, "min_lon": 139.76, "max_lat": 35.69)";
    CHECK(read_throws(query("geospatial_region_zero.json", zero, "kanto.osm.pbf", station)));
    CHECK(read_throws(query("geospatial_region_too_wide.json", too_wide, "kanto.osm.pbf", station)));
    CHECK(read_throws(query("geospatial_region_no_file.json", jis, "", station)));
    for (const char* path : {"../kanto.osm.pbf", "..\\\\kanto.osm.pbf", "C:/kanto.osm.pbf", "C:kanto.osm.pbf", "/kanto.osm.pbf"})
        CHECK(read_throws(query("geospatial_region_path.json", jis, path, station)));
    CHECK(read_throws(query("geospatial_region_swapped.json", jis, "kanto.osm.pbf", swapped)));
    CHECK(read_throws(query("geospatial_region_no_max_lon.json", jis, "kanto.osm.pbf", no_max_lon)));
    CHECK(read_throws(write_json("geospatial_region_no_osm_file.json", R"({
        "script": "geospatial_region", "version": 1, "tile_lat_minutes": 40, "tile_lon_minutes": 60,
        "min_lat": 35.675, "min_lon": 139.76, "max_lat": 35.69, "max_lon": 139.775
    })")));
}

int main() {
    RUN(test_constructor);
    RUN(test_read);
    return test_report();
}
