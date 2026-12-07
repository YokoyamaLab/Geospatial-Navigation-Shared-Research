// Unit test of src/GIS/environment_selector.cpp, on a physical environment built by hand.

#include "GIS/environment_selector.hpp"
#include "GIS/environment_selector/full_environment.hpp"
#include "test_support.hpp"

#include <map>
#include <string>

using namespace geospatial;

// Settings of the test: roads (primary, residential) and parkings, every field asked for.
static PhysicalEnvironmentSettings roads_and_parkings() {
    PhysicalEnvironmentSettings settings;
    settings.edges = {"highway=primary", "highway=residential"};
    settings.nodes = {"amenity=parking"};
    settings.edge_length = settings.edge_osm_id = settings.edge_relations = true;
    settings.node_position = settings.node_osm_id = settings.node_relations = true;
    settings.edge_tags = {"*"};
    settings.node_tags = {"*"};
    return settings;
}

// translate(): keeps the edges whose tags have one of "edges" and their two nodes, and the nodes whose
// tags have one of "nodes"; ids stay the same and the links point inside the new environment.
static void test_translate_keeps_what_is_asked() {
    const PhysicalEnvironment selected = EnvironmentSelector(roads_and_parkings()).translate(full_environment());
    CHECK(selected.edges().size() == 3);  // 10, 11, 12; not the footway 13
    CHECK(selected.edge(10) != nullptr && selected.edge(11) != nullptr && selected.edge(12) != nullptr);
    CHECK(selected.edge(13) == nullptr);
    CHECK(selected.nodes().size() == 4);  // 1, 2, 3 by their edges, 5 by its tag; not 4 nor 6
    CHECK(selected.node(1) && selected.node(2) && selected.node(3) && selected.node(5));
    CHECK(selected.node(4) == nullptr && selected.node(6) == nullptr);
    CHECK(selected.edge(12)->target == selected.node(3));
    CHECK(selected.node(2)->out_edges.size() == 2);  // 11 and 12
}

// translate(): every field asked for is copied; a field not asked for stays empty; tags keep only the
// listed keys, or every key with "*".
static void test_translate_copies_the_fields_asked() {
    const PhysicalEnvironment all = EnvironmentSelector(roads_and_parkings()).translate(full_environment());
    const PhysicalEnvironment::Node& node = *all.node(1);
    CHECK(node.lat == 36.0 && node.lon == 140.0 && node.osm_id == 101);
    CHECK(node.tags.at("name") == "node 1" && node.relations.size() == 1 && node.relations[0].relation_id == 7);
    const PhysicalEnvironment::Edge& edge = *all.edge(10);
    CHECK(edge.length_m == 150.0 && edge.osm_way_id == 900 && edge.tags.size() == 2);
    CHECK(edge.relations.size() == 1 && edge.relations[0].relation_id == 8);

    PhysicalEnvironmentSettings bare;
    bare.edges = {"highway=primary"};
    bare.nodes = {"amenity=parking"};
    bare.edge_tags = {"maxspeed"};
    bare.node_tags = {"amenity"};
    const PhysicalEnvironment few = EnvironmentSelector(bare).translate(full_environment());
    const PhysicalEnvironment::Node& empty_node = *few.node(1);
    CHECK(empty_node.lat == 0.0 && empty_node.lon == 0.0 && empty_node.osm_id == 0);
    CHECK(empty_node.tags.empty() && empty_node.relations.empty());
    CHECK(few.node(5)->tags == (std::map<std::string, std::string>{{"amenity", "parking"}}));
    const PhysicalEnvironment::Edge& bare_edge = *few.edge(10);
    CHECK(bare_edge.length_m == 0.0 && bare_edge.osm_way_id == 0 && bare_edge.relations.empty());
    CHECK(bare_edge.tags == (std::map<std::string, std::string>{{"maxspeed", "50"}}));
}

// translate(): with "edges": [] no edge is kept; with "nodes": [] only the nodes of kept edges are.
static void test_translate_with_empty_lists() {
    PhysicalEnvironmentSettings no_edges = roads_and_parkings();
    no_edges.edges = {};
    const PhysicalEnvironment parkings = EnvironmentSelector(no_edges).translate(full_environment());
    CHECK(parkings.edges().empty() && parkings.nodes().size() == 1 && parkings.node(5) != nullptr);

    PhysicalEnvironmentSettings no_nodes = roads_and_parkings();
    no_nodes.nodes = {};
    const PhysicalEnvironment roads = EnvironmentSelector(no_nodes).translate(full_environment());
    CHECK(roads.edges().size() == 3 && roads.nodes().size() == 3 && roads.node(5) == nullptr);
}

int main() {
    RUN(test_translate_keeps_what_is_asked);
    RUN(test_translate_copies_the_fields_asked);
    RUN(test_translate_with_empty_lists);
    return test_report();
}
