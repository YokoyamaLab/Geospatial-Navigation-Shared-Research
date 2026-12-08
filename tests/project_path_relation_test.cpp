// Relation test of inside_project() and everything that opens a file: each one refuses a path outside the project.

#include "GIS/osm_translator.hpp"
#include "Loaders/region_loader.hpp"
#include "Readers/geospatial_region_reader.hpp"
#include "Savers/region_saver.hpp"
#include "Savers/region_test_graph.hpp"
#include "scripts/GIS/osm_to_graph.hpp"
#include "scripts/choose_file.hpp"
#include "test_support.hpp"

#include <fstream>
#include <functional>
#include <sstream>
#include <string>

using namespace geospatial;

static const std::filesystem::path outside = PROJECT_ROOT_DIR "/../geospatial_outside_test";

static bool refused(const std::function<void()>& access) {
    try {
        access();
    } catch (const std::exception& error) {
        return std::string(error.what()).find("outside the project") != std::string::npos;
    }
    return false;
}

static void test_outside_is_refused() {
    const std::filesystem::path tiny = TEST_FIXTURES_DIR "/tiny.osm.pbf";
    CHECK(refused([] { GeospatialRegionReader(outside / "query.json"); }));
    CHECK(refused([] { RegionLoader(outside, region_test_settings()).load(35.6, 139.6, 35.8, 139.9); }));
    CHECK(refused([] { OsmTranslator(outside / "tiny.osm.pbf"); }));
    CHECK(refused([] { sort_by_zone(outside / "tiny.osm.pbf", Box{}, 40, 60, test_folder() / "outside_test", 0); }));
    CHECK(refused([&] { sort_by_zone(tiny, Box{}, 40, 60, outside, 0); }));
    CHECK(refused([] {
        std::istringstream in("1");
        std::ostringstream out;
        choose_file(outside, "Query", in, out);
    }));
    const std::filesystem::path query = test_folder() / "outside_query.json";
    std::ofstream(query) << R"({"script": "geospatial_region", "version": 1, "osm_file": "tiny.osm.pbf",
        "tile_lat_minutes": 40, "tile_lon_minutes": 60, "min_lat": 35, "min_lon": 139, "max_lat": 36, "max_lon": 140})";
    CHECK(refused([&] { osm_to_graph(outside, query); }));
    CHECK(!RegionSaver(outside, region_test_settings()).save(region_test_graph()));
    CHECK(!std::filesystem::exists(outside));
}

int main() {
    RUN(test_outside_is_refused);
    return test_report();
}
