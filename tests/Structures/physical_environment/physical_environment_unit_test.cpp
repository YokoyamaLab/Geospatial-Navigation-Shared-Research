// Unit tests: one block per function of physical_environment.cpp.
#include "Structures/physical_environment.hpp"
#include "test_support.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace geospatial;

namespace {

void test_add_node() {
    PhysicalEnvironment env;
    PhysicalEnvironment::Node& n = env.add_node(7, 35.68, 139.76);  // id given by the graph
    CHECK(n.id == 7 && n.lat == 35.68 && n.lon == 139.76);
    CHECK(n.osm_id == 0 && n.tags.empty() && n.relations.empty() && n.out_edges.empty());  // filled by the translator
    CHECK_THROWS(env.add_node(7, 0.0, 0.0), std::invalid_argument);
}

void test_add_edge() {
    PhysicalEnvironment env;
    env.add_node(1, 35.680, 139.760);
    env.add_node(2, 35.681, 139.761);
    PhysicalEnvironment::Edge& e = env.add_edge(10, 1, 2);
    CHECK(e.id == 10 && e.target == env.node(2));
    CHECK(env.node(1)->out_edges.size() == 1 && env.node(1)->out_edges[0] == &e);
    CHECK(e.length_m == 0.0 && e.osm_way_id == 0 && e.tags.empty());
    CHECK_THROWS(env.add_edge(10, 2, 1), std::invalid_argument);  // id taken
    CHECK_THROWS(env.add_edge(11, 1, 99), std::out_of_range);     // unknown node
    CHECK_THROWS(env.add_edge(12, 99, 1), std::out_of_range);
    CHECK(env.edges().size() == 1);
}

void test_node_and_edge() {
    PhysicalEnvironment env;
    env.add_node(1, 0.0, 0.0);
    env.add_node(2, 0.0, 0.0);
    env.add_edge(10, 1, 2);
    CHECK(env.node(1) != nullptr && env.node(3) == nullptr);
    CHECK(env.edge(10) != nullptr && env.edge(11) == nullptr);
}

void test_agents_and_tasks_on_node_and_edge() {
    PhysicalEnvironment env;
    env.add_node(1, 0.0, 0.0);
    env.add_node(2, 0.0, 0.0);
    env.add_edge(10, 1, 2);
    CHECK(env.node(1)->agents.empty() && env.node(1)->tasks.empty());
    CHECK(env.edge(10)->agents.empty());

    env.node(1)->agents.insert(3);
    env.node(1)->tasks.insert(7);
    env.edge(10)->agents.insert(4);
    const PhysicalEnvironment& read_only = env;
    CHECK(read_only.node(1)->agents.contains(3) && read_only.node(1)->tasks.contains(7));
    CHECK(read_only.edge(10)->agents.contains(4));
    CHECK(read_only.node(2)->agents.empty());
    CHECK(env.node(3) == nullptr && env.edge(11) == nullptr);
}

void test_nodes_and_edges() {
    PhysicalEnvironment env;
    env.add_node(5, 0.0, 0.0);
    env.add_node(2, 0.0, 0.0);
    env.add_edge(9, 5, 2);
    CHECK(env.nodes().size() == 2 && env.nodes().begin()->first == 2);  // sorted by id
    CHECK(env.edges().size() == 1 && env.edges().begin()->first == 9);
}

void test_copy_and_move() {
    CHECK(!std::is_copy_constructible_v<PhysicalEnvironment>);
    PhysicalEnvironment env;
    env.add_node(1, 0.0, 0.0);
    env.add_node(2, 0.0, 0.0);
    env.add_edge(10, 1, 2);
    const PhysicalEnvironment::Node* target = env.node(2);
    PhysicalEnvironment moved = std::move(env);
    CHECK(moved.node(2) == target && moved.edge(10)->target == target);  // same addresses after a move
}

}  // namespace

int main() {
    RUN(test_add_node);
    RUN(test_add_edge);
    RUN(test_node_and_edge);
    RUN(test_agents_and_tasks_on_node_and_edge);
    RUN(test_nodes_and_edges);
    RUN(test_copy_and_move);
    return test_report();
}
