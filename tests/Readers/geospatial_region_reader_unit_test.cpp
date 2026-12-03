// Unit test of src/Readers/geospatial_region_reader.cpp.

#include "Readers/geospatial_region_reader.hpp"
#include "Readers/write_json.hpp"
#include "test_support.hpp"

#include <stdexcept>

using namespace geospatial;

// GeospatialRegionReader(): opens a good file; refuses a file of another script.
static void test_constructor() {
    GeospatialRegionReader reader(write_json("geospatial_region_open.json",
                                             R"({"script": "geospatial_region", "version": 1})"));
    CHECK_THROWS(GeospatialRegionReader(write_json("geospatial_region_other.json",
                                                   R"({"script": "physical_environment", "version": 1})")),
                 std::runtime_error);
}

// read(): reads a good file; refuses a tile of 0 minutes and a tile wider than the Earth.
static void test_read() {
    const GeospatialRegionSettings settings = GeospatialRegionReader(write_json("geospatial_region_ok.json", R"({
        "script": "geospatial_region",
        "version": 1,
        "tile_lat_minutes": 40,
        "tile_lon_minutes": 60
    })")).read();
    CHECK(settings.tile_lat_minutes == 40);
    CHECK(settings.tile_lon_minutes == 60);

    CHECK_THROWS(GeospatialRegionReader(write_json("geospatial_region_zero.json", R"({
        "script": "geospatial_region",
        "version": 1,
        "tile_lat_minutes": 0,
        "tile_lon_minutes": 60
    })")).read(),
                 std::runtime_error);

    CHECK_THROWS(GeospatialRegionReader(write_json("geospatial_region_too_wide.json", R"({
        "script": "geospatial_region",
        "version": 1,
        "tile_lat_minutes": 40,
        "tile_lon_minutes": 30000
    })")).read(),
                 std::runtime_error);
}

int main() {
    RUN(test_constructor);
    RUN(test_read);
    return test_report();
}
