// Relation tests: pairs of functions of physical_environment_translator.cpp working together.
#include "GIS/physical_environment_translator.hpp"
#include "GIS/physical_environment_translator/pe_test_graph.hpp"
#include "test_support.hpp"

using namespace geospatial;

namespace {

// keep_edge decides which edges copy_edge adds.
void test_keep_edge_then_copy_edge() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironmentSettings s = pe_test_settings();
    PhysicalEnvironment env;
    const Node& n1 = *g.node(1);
    for (const Edge* edge : n1.out_edges)
        if (keep_edge(g, n1, *edge, s)) copy_edge(g, n1, *edge, s, env);
    CHECK(env.edges().size() == 2);  // 1 -> 0 (residential) and 1 -> 2 (rail); 1 -> 3 leaves the area
    CHECK(env.node(3) == nullptr);
    CHECK(env.node(1)->out_edges.size() == 2);
}

// copy_edge adds its nodes with copy_node: a node shared by two edges is added once, with its fields.
void test_copy_edge_then_copy_node() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironmentSettings s = pe_test_settings();
    PhysicalEnvironment env;
    copy_edge(g, *g.node(0), *g.edge(g.ways.at(100).edges[0]), s, env);  // 0 -> 1
    copy_edge(g, *g.node(1), *g.edge(g.ways.at(101).edges[0]), s, env);  // 1 -> 2
    CHECK(env.nodes().size() == 3 && env.node(1)->osm_id == 2);
    CHECK(env.node(0)->out_edges[0]->target->out_edges[0]->target == env.node(2));  // 0 -> 1 -> 2 by pointers
}

// keep_node and copy_node add a node kept for its tags, even if an edge already added it.
void test_keep_node_then_copy_node() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironmentSettings s = pe_test_settings();
    PhysicalEnvironment env;
    copy_edge(g, *g.node(1), *g.edge(g.ways.at(101).edges[0]), s, env);  // adds node 2
    for (const auto& [id, node] : g.nodes())
        if (keep_node(node, s)) copy_node(node, s, env);
    CHECK(env.nodes().size() == 3);  // nodes 1, 2 of the edge, and 5 for its tag; 2 is not doubled
    CHECK(env.node(2)->tags.at("amenity") == "parking");
}

}  // namespace

int main() {
    RUN(test_keep_edge_then_copy_edge);
    RUN(test_copy_edge_then_copy_node);
    RUN(test_keep_node_then_copy_node);
    return test_report();
}
