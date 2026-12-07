// End-to-end test of scripts/GIS/osm_to_graph.cpp: a query and a .pbf in a test data folder give the tiles.

#include "scripts/GIS/osm_to_graph.hpp"
#include "test_support.hpp"

#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

using namespace geospatial;

// Returns a new empty test data folder `name` holding OSM/tiny.osm.pbf (fixtures of the OSM translator).
static std::filesystem::path data_folder(const std::string& name) {
    const std::filesystem::path data = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(data);
    std::filesystem::create_directories(data / "OSM");
    std::filesystem::create_directories(data / "query");
    std::filesystem::copy_file(TEST_FIXTURES_DIR "/tiny.osm.pbf", data / "OSM" / "tiny.osm.pbf");
    return data;
}

// Writes in <data>/query the geospatial region query `name` for the .pbf `osm_file` and the box `box`.
static std::filesystem::path query(const std::filesystem::path& data, const std::string& name,
                                   const std::string& osm_file, const std::string& box) {
    const std::filesystem::path file = data / "query" / name;
    std::ofstream(file) << R"({"script": "geospatial_region", "version": 1,
        "tile_lat_minutes": 40, "tile_lon_minutes": 60, "osm_file": ")" + osm_file + R"(", )" + box + "}";
    return file;
}

// Returns the OSM ids of the list `list` of a tile.
static std::set<std::int64_t> ids(const nlohmann::json& tile, const std::string& list) {
    std::set<std::int64_t> found;
    for (const nlohmann::json& element : tile.at(list)) found.insert(element.at("osm_id").get<std::int64_t>());
    return found;
}

static const std::string around_station = R"("min_lat": 35.675, "min_lon": 139.75, "max_lat": 35.69, "max_lon": 139.775)";

// osm_to_graph(): the whole tiny file goes into tile 53_139 of data/regions/40x60.
static void test_osm_to_graph() {
    const std::filesystem::path data = data_folder("osm_to_graph_e2e_test");
    CHECK(osm_to_graph(data, query(data, "tiny.json", "tiny.osm.pbf", around_station)));
    const std::filesystem::path tile = data / "regions" / "40x60" / "53_139.json";
    CHECK(std::filesystem::exists(tile));
    const nlohmann::json json = nlohmann::json::parse(std::ifstream(tile));
    CHECK(ids(json, "nodes") == (std::set<std::int64_t>{1, 2, 3, 4}));
    CHECK(json.at("linked_nodes").empty());
    CHECK(json.at("edges").size() == 6);
    CHECK(ids(json, "ways") == (std::set<std::int64_t>{10, 11}));
    CHECK(ids(json, "relations") == (std::set<std::int64_t>{20, 21}));
}

// osm_to_graph(): a box leaving out node 4 gives a tile without it, nor the edges to it.
static void test_osm_to_graph_box() {
    const std::filesystem::path data = data_folder("osm_to_graph_box_e2e_test");
    const std::string without_4 = R"("min_lat": 35.679, "min_lon": 139.759, "max_lat": 35.6815, "max_lon": 139.7615)";
    CHECK(osm_to_graph(data, query(data, "without_4.json", "tiny.osm.pbf", without_4)));
    const nlohmann::json json = nlohmann::json::parse(std::ifstream(data / "regions" / "40x60" / "53_139.json"));
    CHECK(ids(json, "nodes") == (std::set<std::int64_t>{1, 2, 3}));
    CHECK(json.at("edges").size() == 4);
}

// osm_to_graph(): throws for a .pbf missing from data/OSM and for a bad query; returns false when the tiles
// cannot be written (a file is in the way of data/regions).
static void test_osm_to_graph_refuses() {
    const std::filesystem::path data = data_folder("osm_to_graph_refuses_e2e_test");
    CHECK_THROWS(osm_to_graph(data, query(data, "missing.json", "kanto.osm.pbf", around_station)), std::runtime_error);
    CHECK_THROWS(osm_to_graph(data, query(data, "no_box.json", "tiny.osm.pbf", R"("min_lat": 35.675)")), std::runtime_error);
    std::ofstream(data / "regions") << "a file, not a folder";
    CHECK(!osm_to_graph(data, query(data, "tiny.json", "tiny.osm.pbf", around_station)));
}

int main() {
    RUN(test_osm_to_graph);
    RUN(test_osm_to_graph_box);
    RUN(test_osm_to_graph_refuses);
    return test_report();
}
