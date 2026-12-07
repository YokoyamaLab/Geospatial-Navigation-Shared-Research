// Unit test of src/Savers/physical_environment_saver.cpp.

#include "GIS/environment_selector/full_environment.hpp"
#include "Savers/physical_environment_saver.hpp"
#include "test_support.hpp"

#include <fstream>
#include <map>
#include <string>

using namespace geospatial;

// Settings of the test: experiment "basic", region "test", area 35.0, 139.0 to 42.0, 146.0.
static PhysicalEnvironmentSettings basic_test() {
    PhysicalEnvironmentSettings settings;
    settings.experiment = "basic";
    settings.region = "test";
    settings.min_lat = 35.0;
    settings.min_lon = 139.0;
    settings.max_lat = 42.0;
    settings.max_lon = 146.0;
    return settings;
}

// file(): <folder>/<experiment>_<region>.json.
static void test_file() {
    CHECK(PhysicalEnvironmentSaver("data/area", basic_test()).file() == std::filesystem::path("data/area/basic_test.json"));
}

// save(): writes one file starting with the header "area", then every node and every edge with every field
// (an edge with its source); returns false when the file cannot be written (a file is in the way of the folder).
static void test_save() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "physical_environment_saver_test";
    std::filesystem::remove_all(folder);
    const PhysicalEnvironmentSaver saver(folder, basic_test());
    CHECK(saver.save(full_environment()));

    std::ifstream in(saver.file());
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(text.rfind("{\"area\":", 0) == 0);  // the header comes first
    const nlohmann::json json = nlohmann::json::parse(text);
    const nlohmann::json& area = json.at("area");
    CHECK(area.at("experiment") == "basic" && area.at("region") == "test");
    CHECK(area.at("min_lat") == 35.0 && area.at("min_lon") == 139.0 && area.at("max_lat") == 42.0 && area.at("max_lon") == 146.0);

    CHECK(json.at("nodes").size() == 6 && json.at("edges").size() == 4);
    const nlohmann::json& node = json.at("nodes")[0];
    CHECK(node.at("id") == 1 && node.at("lat") == 36.0 && node.at("lon") == 140.0 && node.at("osm_id") == 101);
    CHECK(node.at("tags").at("name") == "node 1");
    CHECK(node.at("relations").size() == 1 && node.at("relations")[0].at("relation_id") == 7);
    CHECK(node.at("relations")[0].at("role") == "stop");
    const nlohmann::json& edge = json.at("edges")[0];
    CHECK(edge.at("id") == 10 && edge.at("source") == 1 && edge.at("target") == 2);
    CHECK(edge.at("length_m") == 150.0 && edge.at("osm_way_id") == 900);
    CHECK(edge.at("tags") == (nlohmann::json{{"highway", "primary"}, {"maxspeed", "50"}}));
    CHECK(edge.at("relations").size() == 1 && edge.at("relations")[0].at("relation_id") == 8);
    CHECK(json.at("edges")[3].at("source") == 3 && json.at("edges")[3].at("target") == 4);  // 13: 3->4

    CHECK(PhysicalEnvironmentSaver(folder, basic_test()).save(PhysicalEnvironment{}));  // replaced
    CHECK(nlohmann::json::parse(std::ifstream(saver.file())).at("nodes").empty());

    std::ofstream(folder / "blocked") << "a file, not a folder";
    CHECK(!PhysicalEnvironmentSaver(folder / "blocked", basic_test()).save(full_environment()));
}

int main() {
    RUN(test_file);
    RUN(test_save);
    return test_report();
}
