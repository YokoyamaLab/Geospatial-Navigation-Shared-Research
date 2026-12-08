// Unit test of src/Loaders/region_loader.cpp, on tile files written by hand.

#include "Loaders/region_loader.hpp"
#include "test_support.hpp"

#include <fstream>
#include <stdexcept>

using namespace geospatial;

// Writes the two tiles of the test in `folder` (tiles of 40x60):
//   53_139: nodes 101, 102; linked node 103 (a copy named "copy"); edges 101->102, 102->101, 102->103,
//           103->102, and 102->999 (999 is in no tile); way 900; relation 7
//   53_140: node 103 (named "home"); linked node 102; edges 102->103, 103->102; way 900 (copy); relation 7 (copy)
static void write_tiles(const std::filesystem::path& folder) {
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder / "40x60");
    const std::string meta = R"({"version": 3, "changeset": 55, "timestamp": 1700000000, "uid": 42, "user": "taro", "visible": true})";
    const std::string way = R"({"osm_id": 900, "tags": {"highway": "primary"}, "meta": )" + meta +
                            R"(, "relations": [{"relation_id": 7, "role": ""}], "node_refs": [101, 102, 103]})";
    const std::string relation = R"({"osm_id": 7, "tags": {"type": "route"}, "meta": )" + meta +
                                 R"(, "relations": [], "members": [{"type": "w", "ref": 900, "role": ""}]})";
    const std::string node_102 = R"({"osm_id": 102, "lat": 35.69, "lon": 139.77, "tags": {}, "meta": )" + meta + R"(, "relations": []})";
    const std::string crossing = R"({"source": 102, "target": 103, "length_m": 30000.0, "way": 900},
                  {"source": 103, "target": 102, "length_m": 30000.0, "way": 900})";
    std::ofstream(folder / "40x60" / "53_139.json.gz") << R"({
        "nodes": [{"osm_id": 101, "lat": 35.68, "lon": 139.76, "tags": {"highway": "traffic_signals"}, "meta": )" + meta + R"(, "relations": []},
                  )" + node_102 + R"(],
        "linked_nodes": [{"osm_id": 103, "lat": 35.70, "lon": 140.10, "tags": {"name": "copy"}, "meta": )" + meta + R"(, "relations": []}],
        "edges": [{"source": 101, "target": 102, "length_m": 1100.0, "way": 900},
                  {"source": 102, "target": 101, "length_m": 1100.0, "way": 900},
                  )" + crossing + R"(,
                  {"source": 102, "target": 999, "length_m": 10.0, "way": 900}],
        "ways": [)" + way + R"(],
        "relations": [)" + relation + R"(]})";
    std::ofstream(folder / "40x60" / "53_140.json.gz") << R"({
        "nodes": [{"osm_id": 103, "lat": 35.70, "lon": 140.10, "tags": {"name": "home"}, "meta": )" + meta + R"(, "relations": []}],
        "linked_nodes": [)" + node_102 + R"(],
        "edges": [)" + crossing + R"(],
        "ways": [)" + way + R"(],
        "relations": [)" + relation + R"(]})";
}

// Returns the node with this OSM id in `graph`, or nullptr.
static const Node* by_osm_id(const Graph& graph, std::int64_t osm_id) {
    for (const auto& [id, node] : graph.nodes())
        if (node.osm.osm_id == osm_id) return &node;
    return nullptr;
}

// load(): one tile gives its nodes, its linked nodes and its edges whose two nodes are loaded (none lost at
// the border); two tiles give each node, edge, way and relation once, a node of a loaded tile winning over
// its copies; a box with no tile file gives an empty graph; a broken tile file throws.
static void test_load() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_loader_test";
    write_tiles(folder);
    GeospatialRegionSettings settings;
    settings.tile_lat_minutes = 40;
    settings.tile_lon_minutes = 60;
    const RegionLoader loader(folder, settings);

    const Graph tokyo = loader.load(35.60, 139.60, 35.80, 139.90);  // tile 53_139 only
    CHECK(tokyo.nodes().size() == 3);  // 101, 102, and the linked node 103
    CHECK(by_osm_id(tokyo, 103) != nullptr && by_osm_id(tokyo, 103)->osm.tags.at("name") == "copy");
    CHECK(tokyo.edges().size() == 4);  // 102->999 dropped: 999 is not loaded
    CHECK(tokyo.ways.size() == 1 && tokyo.ways.at(900).edges.size() == 4);
    CHECK(tokyo.ways.at(900).osm.tags.at("highway") == "primary");
    CHECK(tokyo.relations.size() == 1 && tokyo.relations.at(7).members.size() == 1);
    CHECK(tokyo.relations.at(7).members[0].type == 'w' && tokyo.relations.at(7).members[0].ref == 900);
    const Node& first = tokyo.nodes().begin()->second;
    CHECK(first.osm.osm_id == 101 && first.lat == 35.68 && first.lon == 139.76);
    CHECK(first.osm.tags.at("highway") == "traffic_signals");
    CHECK(first.osm.meta.version == 3 && first.osm.meta.user == "taro" && first.osm.meta.timestamp == 1700000000);

    const Graph both = loader.load(35.60, 139.60, 35.80, 140.20);  // tiles 53_139 and 53_140
    CHECK(both.nodes().size() == 3);
    CHECK(by_osm_id(both, 103)->osm.tags.at("name") == "home");
    CHECK(both.edges().size() == 4);  // 102->103 and 103->102 are in both tiles: loaded once
    CHECK(both.ways.size() == 1 && both.ways.at(900).edges.size() == 4);
    CHECK(both.relations.size() == 1);

    CHECK(loader.load(-10.0, -10.0, -9.0, -9.0).nodes().empty());

    std::ofstream(folder / "40x60" / "53_139.json.gz") << "{ broken";
    CHECK_THROWS(loader.load(35.60, 139.60, 35.80, 139.90), std::runtime_error);
}

int main() {
    RUN(test_load);
    return test_report();
}
