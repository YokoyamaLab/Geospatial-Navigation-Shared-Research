// End-to-end test of scripts/GIS/osm_to_graph.cpp: a query and a .pbf in a test data folder give the tiles.

#include "GIS/osm_translator.hpp"
#include "Loaders/region_loader.hpp"
#include "Savers/region_saver.hpp"
#include "scripts/GIS/osm_to_graph.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <fstream>
#include <map>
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

// osm_to_graph(): with a box leaving out node 4, linked to node 3, the tile holds it as a linked node.
static void test_osm_to_graph_box() {
    const std::filesystem::path data = data_folder("osm_to_graph_box_e2e_test");
    const std::string without_4 = R"("min_lat": 35.679, "min_lon": 139.759, "max_lat": 35.6815, "max_lon": 139.7615)";
    CHECK(osm_to_graph(data, query(data, "without_4.json", "tiny.osm.pbf", without_4)));
    const nlohmann::json json = nlohmann::json::parse(std::ifstream(data / "regions" / "40x60" / "53_139.json"));
    CHECK(ids(json, "nodes") == (std::set<std::int64_t>{1, 2, 3}));
    CHECK(ids(json, "linked_nodes") == (std::set<std::int64_t>{4}));
    CHECK(json.at("edges").size() == 6);
}

// osm_to_graph(): two tiles made by two queries stay linked; the second query leaves the first tile as it is.
static void test_osm_to_graph_two_queries() {
    const std::filesystem::path data = data_folder("osm_to_graph_two_queries_e2e_test");
    const auto tile_query = [&](const std::string& name, const std::string& box) {
        const std::filesystem::path file = data / "query" / name;
        std::ofstream(file) << R"({"script": "geospatial_region", "version": 1, "osm_file": "tiny.osm.pbf",
            "tile_lat_minutes": 2.14089, "tile_lon_minutes": 60, )" + box + "}";  // border at 35.6815, between 3 and 4
        return file;
    };
    const std::filesystem::path south =
        tile_query("south.json", R"("min_lat": 35.679, "min_lon": 139.7, "max_lat": 35.6814, "max_lon": 139.8)");
    const std::filesystem::path north =
        tile_query("north.json", R"("min_lat": 35.6816, "min_lon": 139.7, "max_lat": 35.683, "max_lon": 139.8)");
    CHECK(osm_to_graph(data, south));
    CHECK(osm_to_graph(data, north));

    const std::filesystem::path tiles = data / "regions" / "2.14089x60";
    const nlohmann::json south_tile = nlohmann::json::parse(std::ifstream(tiles / "999_139.json"));
    const nlohmann::json north_tile = nlohmann::json::parse(std::ifstream(tiles / "1000_139.json"));
    CHECK(ids(south_tile, "nodes") == (std::set<std::int64_t>{1, 2, 3}));
    CHECK(ids(north_tile, "nodes") == (std::set<std::int64_t>{4}));

    const Graph graph = RegionLoader(data / "regions", GeospatialRegionReader(south).read()).load(35.679, 139.7, 35.683, 139.8);
    CHECK(graph.nodes().size() == 4);
    CHECK(graph.edges().size() == 6);  // 3-4, which crosses the border, once in each direction
}

// osm_to_graph(): the whole Earth in tiles of 5 x 7.5 minutes (JIS 2nd mesh) gives every tile holding a node, no other.
static void test_osm_to_graph_all_earth() {
    const std::filesystem::path data = data_folder("osm_to_graph_all_earth_e2e_test");
    std::ofstream(data / "OSM" / "earth.osm") << R"(<osm version="0.6">
        <node id="1" version="1" lat="35.68" lon="139.76"/>
        <node id="2" version="1" lat="35.68" lon="139.88"/>
        <node id="3" version="1" lat="34.69" lon="135.51"/>
        <node id="4" version="1" lat="-23.55" lon="-46.63"/>
        <node id="5" version="1" lat="40.71" lon="-74.01"/>
        <node id="6" version="1" lat="90" lon="180"/>
        <node id="7" version="1" lat="-90" lon="-180"/>
        <way id="10" version="1"><nd ref="1"/><nd ref="2"/></way></osm>)";
    const std::filesystem::path earth = data / "query" / "earth.json";
    std::ofstream(earth) << R"({"script": "geospatial_region", "version": 1, "osm_file": "earth.osm",
        "tile_lat_minutes": 5, "tile_lon_minutes": 7.5, "min_lat": -90, "min_lon": -180, "max_lat": 90, "max_lon": 180})";
    CHECK(osm_to_graph(data, earth));

    const std::map<std::string, std::int64_t> expected{{"428_1118.json", 1},  {"428_1119.json", 2},  {"416_1084.json", 3},
                                                       {"-283_-374.json", 4}, {"488_-593.json", 5},  {"1080_1440.json", 6},
                                                       {"-1080_-1440.json", 7}};
    std::map<std::string, std::int64_t> written;
    for (const auto& entry : std::filesystem::directory_iterator(data / "regions" / "5x7.5")) {
        const nlohmann::json tile = nlohmann::json::parse(std::ifstream(entry.path()));
        CHECK(tile.at("nodes").size() == 1);
        written[entry.path().filename().string()] = tile.at("nodes").at(0).at("osm_id").get<std::int64_t>();
    }
    CHECK(written == expected);
}

static std::map<std::string, nlohmann::json> sorted_tiles(const std::filesystem::path& folder) {
    std::map<std::string, nlohmann::json> tiles;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        nlohmann::json tile = nlohmann::json::parse(std::ifstream(entry.path()));
        for (nlohmann::json& list : tile) std::sort(list.begin(), list.end());
        tiles[entry.path().filename().string()] = tile;
    }
    return tiles;
}

// osm_to_graph(): zone by zone, with much or no memory, gives the tiles of the whole graph translated at once; the two
// tiles are in one zone (2.14089), then in two (21.4089).
static void test_osm_to_graph_by_zone() {
    for (const std::string tile_size : {"2.14089", "21.4089"}) {
        const std::filesystem::path data = data_folder("osm_to_graph_by_zone_e2e_test");
        const std::filesystem::path earth = data / "query" / "earth.json";
        std::ofstream(earth) << R"({"script": "geospatial_region", "version": 1, "osm_file": "tiny.osm.pbf",
            "tile_lon_minutes": 60, "min_lat": -90, "min_lon": -180, "max_lat": 90, "max_lon": 180,
            "tile_lat_minutes": )" << tile_size << "}";
        const Graph graph = OsmTranslator(data / "OSM" / "tiny.osm.pbf").translate(Graph{});
        CHECK(RegionSaver(data / "at_once", GeospatialRegionReader(earth).read()).save(graph));
        const std::map<std::string, nlohmann::json> expected = sorted_tiles(data / "at_once" / (tile_size + "x60"));
        CHECK(expected.size() == 2);

        for (const std::size_t max_bytes : {std::size_t{0}, std::size_t{1'000'000}}) {
            std::filesystem::remove_all(data / "regions");
            CHECK(osm_to_graph(data, earth, max_bytes));
            CHECK(sorted_tiles(data / "regions" / (tile_size + "x60")) == expected);
            CHECK(!std::filesystem::exists(data / "OSM" / "temporary"));
        }
    }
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
    RUN(test_osm_to_graph_two_queries);
    RUN(test_osm_to_graph_all_earth);
    RUN(test_osm_to_graph_by_zone);
    RUN(test_osm_to_graph_refuses);
    return test_report();
}
