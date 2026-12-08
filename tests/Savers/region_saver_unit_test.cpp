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
// a node goes into the tile of its position, an edge into the tiles of its two nodes, each of these tiles
// getting a copy of the other node in "linked_nodes"; a way and a relation go into every tile holding one
// of their members.
static void test_save() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_saver_test";
    std::filesystem::remove_all(folder);
    CHECK(RegionSaver(folder, region_test_settings()).save(region_test_graph()));

    std::set<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(folder / "40x60")) files.insert(entry.path().filename().string());
    CHECK(files == (std::set<std::string>{"-1_-1.json", "52_135.json", "53_139.json", "53_140.json", "54_139.json"}));

    const nlohmann::json tokyo = tile(folder, "53_139");
    CHECK(ids(tokyo, "nodes") == (std::set<std::int64_t>{101, 102}));
    CHECK(ids(tokyo, "linked_nodes") == (std::set<std::int64_t>{103, 104}));  // each copied once
    CHECK(tokyo.at("linked_nodes").size() == 2);
    CHECK(tokyo.at("edges").size() == 6);  // 101->102, 102->101, 102->103, 103->102, 102->104, 104->102
    CHECK(ids(tokyo, "ways") == (std::set<std::int64_t>{900, 901}));
    CHECK(ids(tokyo, "relations") == (std::set<std::int64_t>{7, 8}));

    const nlohmann::json east = tile(folder, "53_140");
    CHECK(ids(east, "nodes") == (std::set<std::int64_t>{103}));
    CHECK(ids(east, "linked_nodes") == (std::set<std::int64_t>{102}));
    CHECK(east.at("edges").size() == 2);  // 102->103, 103->102
    CHECK(ids(east, "ways") == (std::set<std::int64_t>{900}));
    CHECK(ids(east, "relations") == (std::set<std::int64_t>{7, 8}));

    const nlohmann::json north = tile(folder, "54_139");
    CHECK(ids(north, "nodes") == (std::set<std::int64_t>{104}));
    CHECK(ids(north, "linked_nodes") == (std::set<std::int64_t>{102}));
    CHECK(north.at("edges").size() == 2);  // 102->104, and 104->102 which belongs to no way
    CHECK(ids(north, "ways") == (std::set<std::int64_t>{901}));
    CHECK(ids(north, "relations") == (std::set<std::int64_t>{10}));
    CHECK(north.at("linked_nodes")[0].at("lat") == 35.69);  // a full copy: position and OSM data
    CHECK(north.at("linked_nodes")[0].at("meta").at("version") == 0);

    const nlohmann::json osaka = tile(folder, "52_135");  // a lone node: the five lists are still there
    CHECK(ids(osaka, "nodes") == (std::set<std::int64_t>{105}));
    CHECK(osaka.at("linked_nodes").empty() && osaka.at("edges").empty());
    CHECK(osaka.at("ways").empty() && osaka.at("relations").empty());
}

// save(): an edge crossing a border in one direction only is still in both tiles, each with a copy of the
// node on the other side.
static void test_save_one_way_across() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_saver_one_way_test";
    std::filesystem::remove_all(folder);
    Graph graph;
    OsmData a;
    a.osm_id = 1;
    OsmData b;
    b.osm_id = 2;
    const GeoId west = graph.add_node(35.68, 139.90, a);  // tile 53_139
    const GeoId east = graph.add_node(35.68, 140.10, b);  // tile 53_140
    graph.add_edge(west, east, 18000.0, 0);
    CHECK(RegionSaver(folder, region_test_settings()).save(graph));

    const nlohmann::json tokyo = tile(folder, "53_139");
    CHECK(ids(tokyo, "nodes") == (std::set<std::int64_t>{1}) && ids(tokyo, "linked_nodes") == (std::set<std::int64_t>{2}));
    CHECK(tokyo.at("edges").size() == 1);
    const nlohmann::json chiba = tile(folder, "53_140");
    CHECK(ids(chiba, "nodes") == (std::set<std::int64_t>{2}) && ids(chiba, "linked_nodes") == (std::set<std::int64_t>{1}));
    CHECK(chiba.at("edges").size() == 1 && chiba.at("edges")[0].at("source") == 1);
}

// save(): a node outside the box is only a linked node, even in the same tile; its own tile is not written, and an
// edge between two nodes outside is left out.
static void test_save_outside_box() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_saver_outside_box_test";
    std::filesystem::remove_all(folder);
    GeospatialRegionSettings settings = region_test_settings();
    settings.min_lat = 35.685;  // only node 102
    settings.min_lon = 139.765;
    settings.max_lat = 35.695;
    settings.max_lon = 139.775;
    Graph graph = region_test_graph();
    GeoId n103 = 0;
    GeoId n104 = 0;
    for (const auto& [id, node] : graph.nodes()) {
        if (node.osm.osm_id == 103) n103 = id;
        if (node.osm.osm_id == 104) n104 = id;
    }
    graph.add_edge(n103, n104, 60000.0, 0);
    CHECK(RegionSaver(folder, settings).save(graph));

    std::set<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(folder / "40x60")) files.insert(entry.path().filename().string());
    CHECK(files == (std::set<std::string>{"53_139.json"}));
    const nlohmann::json tokyo = tile(folder, "53_139");
    CHECK(ids(tokyo, "nodes") == (std::set<std::int64_t>{102}));
    CHECK(ids(tokyo, "linked_nodes") == (std::set<std::int64_t>{101, 103, 104}));
    CHECK(tokyo.at("linked_nodes").size() == 3);
    CHECK(tokyo.at("edges").size() == 6);  // every edge of 102, not 103->104
    CHECK(ids(tokyo, "ways") == (std::set<std::int64_t>{900, 901}));
}

// save(): returns false, writing nothing, when a node has no OSM id; returns false when a file
// cannot be written (a file is in the way of the folder).
static void test_save_refuses() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_saver_refuses_test";
    std::filesystem::remove_all(folder);
    Graph no_osm_id;
    no_osm_id.add_node(35.68, 139.76);
    CHECK(!RegionSaver(folder, region_test_settings()).save(no_osm_id));
    CHECK(!std::filesystem::exists(folder));

    std::filesystem::create_directories(folder);
    std::ofstream(folder / "40x60") << "a file, not a folder";
    CHECK(!RegionSaver(folder, region_test_settings()).save(region_test_graph()));
}

int main() {
    RUN(test_save);
    RUN(test_save_one_way_across);
    RUN(test_save_outside_box);
    RUN(test_save_refuses);
    return test_report();
}
