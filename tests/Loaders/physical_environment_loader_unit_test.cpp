// Unit test of src/Loaders/physical_environment_loader.cpp.

#include "Loaders/physical_environment_loader.hpp"
#include "Savers/region_test_graph.hpp"
#include "test_support.hpp"

#include <fstream>
#include <map>
#include <string>

using namespace geospatial;

// Returns the id of the node with this OSM id in `graph`.
static GeoId id_of(const Graph& graph, std::int64_t osm_id) {
    for (const auto& [id, node] : graph.nodes())
        if (node.osm.osm_id == osm_id) return id;
    return static_cast<GeoId>(-1);
}

// from_graph(): keeps the nodes inside the box (borders included) with every field and the graph ids, and the
// edges whose two nodes are inside, with the tags and relations of their way (none for an edge of no way).
static void test_from_graph() {
    const Graph graph = region_test_graph();
    const GeoId n101 = id_of(graph, 101);
    const GeoId n102 = id_of(graph, 102);
    const GeoId n104 = id_of(graph, 104);

    const PhysicalEnvironment tokyo = PhysicalEnvironmentLoader::from_graph(graph, 35.68, 139.76, 35.69, 139.77);
    CHECK(tokyo.nodes().size() == 2 && tokyo.node(n101) != nullptr && tokyo.node(n102) != nullptr);  // borders
    CHECK(tokyo.edges().size() == 2);  // 101->102, 102->101; 102->103 and 102->104 leave the box
    const PhysicalEnvironment::Node& node = *tokyo.node(n101);
    CHECK(node.lat == 35.68 && node.lon == 139.76 && node.osm_id == 101);
    CHECK(node.tags.at("highway") == "traffic_signals");
    CHECK(node.relations.size() == 1 && node.relations[0].relation_id == 7 && node.relations[0].role == "stop");
    const PhysicalEnvironment::Edge& edge = *tokyo.node(n101)->out_edges.at(0);
    CHECK(edge.target == tokyo.node(n102) && edge.length_m == 1100.0 && edge.osm_way_id == 900);
    CHECK((edge.tags == std::map<std::string, std::string>{{"highway", "primary"}, {"maxspeed", "50"}}));
    CHECK(edge.relations.size() == 1 && edge.relations[0].relation_id == 7);
    CHECK(tokyo.edge(edge.id) == &edge);  // same id as in the graph

    const PhysicalEnvironment north = PhysicalEnvironmentLoader::from_graph(graph, 35.68, 139.4, 36.2, 139.8);
    CHECK(north.nodes().size() == 3 && north.edges().size() == 4);  // 101<->102, 102->104, 104->102
    const PhysicalEnvironment::Edge& no_way = *north.node(n104)->out_edges.at(0);
    CHECK(no_way.osm_way_id == 0 && no_way.tags.empty() && no_way.relations.empty() && no_way.length_m == 50000.0);

    CHECK(PhysicalEnvironmentLoader::from_graph(graph, 10.0, 10.0, 11.0, 11.0).nodes().empty());
}

// load(): reads the tiles the box touches, then cuts at the box: the linked node of another tile and the
// edges to it are dropped; a broken tile file throws.
static void test_load() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "physical_environment_loader_test";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder / "40x60");
    const std::string meta = R"({"version": 1, "changeset": 0, "timestamp": 0, "uid": 0, "user": "", "visible": true})";
    std::ofstream(folder / "40x60" / "53_139.json.gz") << R"({
        "nodes": [{"osm_id": 1, "lat": 35.68, "lon": 139.76, "tags": {}, "meta": )" + meta + R"(, "relations": []},
                  {"osm_id": 2, "lat": 35.69, "lon": 139.77, "tags": {}, "meta": )" + meta + R"(, "relations": []}],
        "linked_nodes": [{"osm_id": 3, "lat": 35.70, "lon": 140.10, "tags": {}, "meta": )" + meta + R"(, "relations": []}],
        "edges": [{"source": 1, "target": 2, "length_m": 1100.0, "way": 9},
                  {"source": 2, "target": 3, "length_m": 30000.0, "way": 9}],
        "ways": [{"osm_id": 9, "tags": {"highway": "primary"}, "meta": )" + meta + R"(, "relations": [], "node_refs": [1, 2, 3]}],
        "relations": []})";
    GeospatialRegionSettings settings;
    settings.tile_lat_minutes = 40;
    settings.tile_lon_minutes = 60;
    const PhysicalEnvironmentLoader loader(folder, settings);

    const PhysicalEnvironment environment = loader.load(35.6, 139.7, 35.75, 139.8);
    CHECK(environment.nodes().size() == 2 && environment.edges().size() == 1);
    const PhysicalEnvironment::Edge& edge = environment.edges().begin()->second;
    CHECK(edge.length_m == 1100.0 && edge.osm_way_id == 9 && edge.tags.at("highway") == "primary");

    std::ofstream(folder / "40x60" / "53_139.json.gz") << "{ broken";
    CHECK_THROWS(loader.load(35.6, 139.7, 35.75, 139.8), std::runtime_error);
}

int main() {
    RUN(test_from_graph);
    RUN(test_load);
    return test_report();
}
