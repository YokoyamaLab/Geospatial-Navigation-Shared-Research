// Relation tests: each block checks two functions of graph.cpp working together.
#include "geospatial/structure/graph.hpp"
#include "test_support.hpp"

#include <random>
#include <vector>

using namespace geospatial;

namespace {

std::mt19937_64 rng(20261203);

// Returns a random number in [lo, hi].
double uniform(double lo, double hi) {
    return std::uniform_real_distribution<double>(lo, hi)(rng);
}

// Returns a graph of random nodes (some stacked on one place) and random edges.
Graph random_graph(std::vector<GeoId>& node_ids, std::vector<GeoId>& edge_ids) {
    Graph g;
    for (int i = 0; i < 3000; ++i) node_ids.push_back(g.add_node(uniform(35.60, 35.80), uniform(139.60, 139.90)));
    for (int i = 0; i < 20; ++i) node_ids.push_back(g.add_node(35.7, 139.7));  // same place
    std::uniform_int_distribution<std::size_t> pick(0, node_ids.size() - 1);
    for (int i = 0; i < 6000; ++i) {
        const GeoId s = node_ids[pick(rng)], t = node_ids[pick(rng)];
        if (s != t) edge_ids.push_back(g.add_edge(s, t));
    }
    return g;
}

// add_node <-> node: ids are 0, 1, 2... in order, and each finds back its own node.
void test_add_node_node() {
    std::vector<GeoId> nodes, edges;
    const Graph g = random_graph(nodes, edges);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        CHECK(nodes[i] == i);
        CHECK(g.node(nodes[i]) != nullptr && g.node(nodes[i])->id == nodes[i]);
    }
    for (std::size_t i = 0; i < edges.size(); ++i) CHECK(edges[i] == i);
}

// add_edge <-> add_node: pointers set by add_edge stay valid after many later insertions.
void test_pointers_survive_insertions() {
    std::vector<GeoId> nodes, edges;
    Graph g = random_graph(nodes, edges);
    for (int i = 0; i < 20000; ++i) g.add_node(uniform(35.60, 35.80), uniform(139.60, 139.90));
    for (std::size_t i = 0; i < 1000; ++i) g.add_edge(nodes[i], nodes[i + 1]);
    for (const auto& [id, e] : g.edges()) CHECK(e.target == g.node(e.target->id));
    for (const auto& [id, n] : g.nodes()) {
        for (const Edge* e : n.out_edges) CHECK(e == g.edge(e->id));
    }
}

}  // namespace

int main() {
    RUN(test_add_node_node);
    RUN(test_pointers_survive_insertions);
    return test_report();
}
