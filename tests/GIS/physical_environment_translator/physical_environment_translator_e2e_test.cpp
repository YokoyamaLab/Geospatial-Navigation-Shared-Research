// Component tests: PhysicalEnvironmentTranslator::translate on the graph of pe_test_graph.hpp.
#include "GIS/physical_environment_translator.hpp"
#include "GIS/physical_environment_translator/pe_test_graph.hpp"
#include "test_support.hpp"

using namespace geospatial;

namespace {

void test_translate() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironment env = PhysicalEnvironmentTranslator(pe_test_settings()).translate(g);
    CHECK(env.edges().size() == 4);  // ways 100 and 101, both directions
    CHECK(env.nodes().size() == 4);  // 0, 1, 2 of the edges, 5 for its tag; node 3 is outside, node 4 not asked
    CHECK(env.node(5) != nullptr && env.node(5)->out_edges.empty());
    CHECK(env.node(3) == nullptr && env.node(4) == nullptr && env.edge(8) == nullptr);
    for (const auto& [id, edge] : env.edges()) CHECK(g.edge(id) != nullptr && edge.target->id == g.edge(id)->target->id);
    CHECK(env.node(2)->tags.at("name") == "P");
    CHECK(env.edge(g.ways.at(100).edges[1])->tags.at("oneway") == "yes");
    CHECK(g.nodes().size() == 6 && g.edges().size() == 9);  // the graph is not changed
}

void test_translate_asks_nothing() {
    const Graph g = pe_test_graph();
    PhysicalEnvironmentSettings s = pe_test_settings();
    s.edge_length = s.edge_osm_id = s.edge_relations = false;
    s.node_position = s.node_osm_id = s.node_relations = false;
    s.edge_tags = {};
    s.node_tags = {};
    const PhysicalEnvironment env = PhysicalEnvironmentTranslator(s).translate(g);
    CHECK(env.edges().size() == 4 && env.nodes().size() == 4);  // same elements, only their links
    for (const auto& [id, edge] : env.edges())
        CHECK(edge.length_m == 0.0 && edge.osm_way_id == 0 && edge.tags.empty() && edge.relations.empty());
    for (const auto& [id, node] : env.nodes())
        CHECK(node.lat == 0.0 && node.lon == 0.0 && node.osm_id == 0 && node.tags.empty() && node.relations.empty());
}

void test_translate_other_filters() {
    const Graph g = pe_test_graph();
    PhysicalEnvironmentSettings s = pe_test_settings();
    s.edges = {"railway=rail"};
    s.nodes = {};
    s.edge_tags = {"*"};
    const PhysicalEnvironment env = PhysicalEnvironmentTranslator(s).translate(g);
    CHECK(env.edges().size() == 2 && env.nodes().size() == 2);  // rail only: nodes 1 and 2
    CHECK(env.edge(g.ways.at(101).edges[0])->tags.at("railway") == "rail");
}

// The environment has its own nodes and edges: it stays usable once the graph is gone.
void test_translate_outlives_graph() {
    PhysicalEnvironment env;
    {
        const Graph g = pe_test_graph();
        env = PhysicalEnvironmentTranslator(pe_test_settings()).translate(g);
    }
    const PhysicalEnvironment::Node* n0 = env.node(0);
    CHECK(n0 != nullptr && n0->osm_id == 1);
    CHECK(n0->out_edges[0]->target == env.node(1) && env.node(1)->tags.empty());
}

}  // namespace

int main() {
    RUN(test_translate);
    RUN(test_translate_asks_nothing);
    RUN(test_translate_other_filters);
    RUN(test_translate_outlives_graph);
    return test_report();
}
