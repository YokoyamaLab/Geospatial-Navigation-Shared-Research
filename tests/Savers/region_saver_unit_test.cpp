// Unit test of src/Savers/region_saver.cpp.

#include "Savers/region_saver.hpp"
#include "Savers/region_test_graph.hpp"
#include "test_support.hpp"

#include <fstream>
#include <set>

using namespace geospatial;

// Returns the JSON of the tile file `name` (e.g. "53_139") saved in `folder` with tiles of 40x60.
static nlohmann::json tile(const std::filesystem::path& folder, const std::string& name) {
    std::ifstream in(folder / "40x60" / (name + ".json"));
    return nlohmann::json::parse(in);
}

// Returns the OSM ids found in the list `list` of a tile ("nodes", "ways" or "relations").
static std::set<std::int64_t> ids(const nlohmann::json& tile, const std::string& list) {
    std::set<std::int64_t> found;
    for (const nlohmann::json& element : tile.at(list)) found.insert(element.at("osm_id").get<std::int64_t>());
    return found;
}

// save(): writes one file per tile holding a node, named <row>_<col> (negative south-west of (0, 0));
// a node goes into the tile of its position, an edge into the tile of its source, a way and a relation
// into every tile holding one of their members.
static void test_save() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_saver_test";
    std::filesystem::remove_all(folder);
    CHECK(RegionSaver(folder, region_test_settings).save(region_test_graph()));

    std::set<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(folder / "40x60")) files.insert(entry.path().filename().string());
    CHECK(files == (std::set<std::string>{"-1_-1.json", "52_135.json", "53_139.json", "53_140.json", "54_139.json"}));

    const nlohmann::json tokyo = tile(folder, "53_139");
    CHECK(ids(tokyo, "nodes") == (std::set<std::int64_t>{101, 102}));
    CHECK(tokyo.at("edges").size() == 4);  // 101->102, 102->101, 102->103, 102->104
    CHECK(ids(tokyo, "ways") == (std::set<std::int64_t>{900, 901}));
    CHECK(ids(tokyo, "relations") == (std::set<std::int64_t>{7, 8}));

    const nlohmann::json east = tile(folder, "53_140");
    CHECK(ids(east, "nodes") == (std::set<std::int64_t>{103}));
    CHECK(east.at("edges").size() == 1);  // 103->102
    CHECK(ids(east, "ways") == (std::set<std::int64_t>{900}));
    CHECK(ids(east, "relations") == (std::set<std::int64_t>{7, 8}));

    const nlohmann::json north = tile(folder, "54_139");
    CHECK(ids(north, "nodes") == (std::set<std::int64_t>{104}));
    CHECK(north.at("edges").size() == 1);  // 104->102, which belongs to no way
    CHECK(ids(north, "ways") == (std::set<std::int64_t>{901}));
    CHECK(ids(north, "relations") == (std::set<std::int64_t>{10}));

    const nlohmann::json osaka = tile(folder, "52_135");  // a lone node: the four lists are still there
    CHECK(ids(osaka, "nodes") == (std::set<std::int64_t>{105}));
    CHECK(osaka.at("edges").empty() && osaka.at("ways").empty() && osaka.at("relations").empty());
}

// save(): returns false, writing nothing, when a node has no OSM id; returns false when a file
// cannot be written (a file is in the way of the folder).
static void test_save_refuses() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_saver_refuses_test";
    std::filesystem::remove_all(folder);
    Graph no_osm_id;
    no_osm_id.add_node(35.68, 139.76);
    CHECK(!RegionSaver(folder, region_test_settings).save(no_osm_id));
    CHECK(!std::filesystem::exists(folder));

    std::filesystem::create_directories(folder);
    std::ofstream(folder / "40x60") << "a file, not a folder";
    CHECK(!RegionSaver(folder, region_test_settings).save(region_test_graph()));
}

int main() {
    RUN(test_save);
    RUN(test_save_refuses);
    return test_report();
}
