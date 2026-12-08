// End-to-end tests of scripts/GIS/graph_to_physical_environment.cpp: from the tiles to the file of data/area, then
// the whole line OSM -> Graph -> physical environment.

#include "Savers/region_saver.hpp"
#include "Savers/region_test_graph.hpp"
#include "scripts/GIS/graph_to_physical_environment.hpp"
#include "scripts/GIS/osm_to_graph.hpp"
#include "test_support.hpp"

#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

using namespace geospatial;

// Returns a new empty test data folder `name` holding OSM/tiny.osm.pbf and an empty query folder.
static std::filesystem::path data_folder(const std::string& name) {
    const std::filesystem::path data = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(data);
    std::filesystem::create_directories(data / "OSM");
    std::filesystem::create_directories(data / "query");
    std::filesystem::copy_file(TEST_FIXTURES_DIR "/tiny.osm.pbf", data / "OSM" / "tiny.osm.pbf");
    return data;
}

// Writes in <data>/query the file `name` holding `text`, and returns its path.
static std::filesystem::path write_query(const std::filesystem::path& data, const std::string& name, const std::string& text) {
    const std::filesystem::path file = data / "query" / name;
    std::ofstream(file) << text;
    return file;
}

// Geospatial region query of the tests: tiny.osm.pbf, around Tokyo Station, tiles of 40 x 60 minutes.
static const std::string region_query = R"({"script": "geospatial_region", "version": 1,
    "tile_lat_minutes": 40, "tile_lon_minutes": 60, "osm_file": "tiny.osm.pbf",
    "min_lat": 35.675, "min_lon": 139.75, "max_lat": 35.69, "max_lon": 139.775})";

// Returns a physical environment query named basic/<region>, on the area `area`, keeping the edges `edges` and
// the nodes `nodes`, with lengths, positions, OSM ids and every tag.
static std::string environment_query(const std::string& region, const std::string& area, const std::string& edges,
                                     const std::string& nodes) {
    return R"({"script": "physical_environment", "version": 1, "experiment": "basic", "region": ")" + region + R"(",
        )" + area + R"(, "edges": [)" + edges + R"(], "nodes": [)" + nodes + R"(],
        "edge_length": true, "edge_osm_id": true, "edge_tags": ["*"], "edge_meta": false, "edge_relations": false,
        "node_position": true, "node_osm_id": true, "node_tags": ["*"], "node_meta": false, "node_relations": false})";
}

// Returns the OSM ids of the nodes of a saved physical environment.
static std::set<std::int64_t> node_osm_ids(const nlohmann::json& environment) {
    std::set<std::int64_t> ids;
    for (const nlohmann::json& node : environment.at("nodes")) ids.insert(node.at("osm_id").get<std::int64_t>());
    return ids;
}

// graph_to_physical_environment(): the tiles of region_test_graph() give data/area/basic_test.json, holding the
// primary road 101-102-103 across the border of tiles 53_139 and 53_140.
static void test_graph_to_physical_environment() {
    const std::filesystem::path data = data_folder("graph_to_pe_e2e_test");
    CHECK(RegionSaver(data / "regions", region_test_settings()).save(region_test_graph()));
    const std::string area = R"("min_lat": 35.6, "min_lon": 139.7, "max_lat": 35.75, "max_lon": 140.2)";
    CHECK(graph_to_physical_environment(data, write_query(data, "region.json", region_query),
                                        write_query(data, "pe.json", environment_query("test", area, R"("highway=primary")", ""))));

    const std::filesystem::path file = data / "area" / "basic_test.json";
    CHECK(std::filesystem::exists(file));
    const nlohmann::json json = nlohmann::json::parse(std::ifstream(file));
    CHECK(json.at("area").at("experiment") == "basic" && json.at("area").at("region") == "test");
    CHECK(node_osm_ids(json) == (std::set<std::int64_t>{101, 102, 103}));
    CHECK(json.at("edges").size() == 4);
    for (const nlohmann::json& edge : json.at("edges")) CHECK(edge.at("tags").at("highway") == "primary");
}

// The whole line on tiny.osm.pbf: osm_to_graph() then graph_to_physical_environment(). The residential road and
// the railway make one component (1-2-3-4); with the road only, the parking 4 is not linked and is dropped.
static void test_osm_to_physical_environment() {
    const std::filesystem::path data = data_folder("osm_to_pe_e2e_test");
    const std::filesystem::path region = write_query(data, "region.json", region_query);
    CHECK(osm_to_graph(data, region));
    const std::string area = R"("min_lat": 35.679, "min_lon": 139.759, "max_lat": 35.683, "max_lon": 139.763)";

    const std::string both = R"("highway=residential", "railway=rail")";
    CHECK(graph_to_physical_environment(data, region, write_query(data, "both.json",
                                        environment_query("both", area, both, R"("amenity=parking")"))));
    const nlohmann::json all = nlohmann::json::parse(std::ifstream(data / "area" / "basic_both.json"));
    CHECK(node_osm_ids(all) == (std::set<std::int64_t>{1, 2, 3, 4}));
    CHECK(all.at("edges").size() == 6);
    for (const nlohmann::json& node : all.at("nodes"))
        if (node.at("osm_id") == 4) CHECK(node.at("tags").at("amenity") == "parking" && node.at("lat") == 35.682);

    CHECK(graph_to_physical_environment(data, region, write_query(data, "road.json",
                                        environment_query("road", area, R"("highway=residential")", R"("amenity=parking")"))));
    const nlohmann::json road = nlohmann::json::parse(std::ifstream(data / "area" / "basic_road.json"));
    CHECK(node_osm_ids(road) == (std::set<std::int64_t>{1, 2, 3}));
    CHECK(road.at("edges").size() == 4);
}

// Two queries make two tiles (border at 35.6815, between nodes 3 and 4); the area on both keeps the edge 3-4.
static void test_two_queries_to_physical_environment() {
    const std::filesystem::path data = data_folder("two_queries_to_pe_e2e_test");
    const std::string tiles = R"({"script": "geospatial_region", "version": 1, "osm_file": "tiny.osm.pbf",
        "tile_lat_minutes": 2.14089, "tile_lon_minutes": 60, "min_lon": 139.7, "max_lon": 139.8, )";
    const std::filesystem::path south = write_query(data, "south.json", tiles + R"("min_lat": 35.679, "max_lat": 35.6814})");
    const std::filesystem::path north = write_query(data, "north.json", tiles + R"("min_lat": 35.6816, "max_lat": 35.683})");
    CHECK(osm_to_graph(data, south));
    CHECK(osm_to_graph(data, north));
    CHECK(std::filesystem::exists(data / "regions" / "2.14089x60" / "999_139.json.gz"));
    CHECK(std::filesystem::exists(data / "regions" / "2.14089x60" / "1000_139.json.gz"));

    const std::string area = R"("min_lat": 35.679, "min_lon": 139.759, "max_lat": 35.683, "max_lon": 139.763)";
    const std::string both = R"("highway=residential", "railway=rail")";
    CHECK(graph_to_physical_environment(data, south, write_query(data, "pe.json", environment_query("two", area, both, ""))));
    const nlohmann::json json = nlohmann::json::parse(std::ifstream(data / "area" / "basic_two.json"));
    CHECK(node_osm_ids(json) == (std::set<std::int64_t>{1, 2, 3, 4}));
    CHECK(json.at("edges").size() == 6);
}

// graph_to_physical_environment(): throws for a bad query; returns false when data/area cannot be written.
static void test_graph_to_physical_environment_refuses() {
    const std::filesystem::path data = data_folder("graph_to_pe_refuses_e2e_test");
    const std::filesystem::path region = write_query(data, "region.json", region_query);
    CHECK(osm_to_graph(data, region));
    const std::string area = R"("min_lat": 35.679, "min_lon": 139.759, "max_lat": 35.683, "max_lon": 139.763)";
    const std::filesystem::path environment = write_query(data, "pe.json", environment_query("x", area, "", ""));
    CHECK_THROWS(graph_to_physical_environment(data, environment, environment), std::runtime_error);  // wrong script
    std::ofstream(data / "area") << "a file, not a folder";
    CHECK(!graph_to_physical_environment(data, region, environment));
}

int main() {
    RUN(test_graph_to_physical_environment);
    RUN(test_osm_to_physical_environment);
    RUN(test_two_queries_to_physical_environment);
    RUN(test_graph_to_physical_environment_refuses);
    return test_report();
}
