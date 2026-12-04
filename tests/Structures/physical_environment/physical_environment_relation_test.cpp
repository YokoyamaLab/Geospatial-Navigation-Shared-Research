// Relation tests: add_node and add_edge working together.
#include "Structures/physical_environment.hpp"
#include "test_support.hpp"

using namespace geospatial;

namespace {

// Nodes and edges added in any order link by pointers: node -> edge -> node.
void test_add_node_then_add_edge() {
    PhysicalEnvironment env;
    env.add_node(1, 35.680, 139.760);
    env.add_node(2, 35.681, 139.761);
    env.add_node(3, 35.682, 139.762);
    env.add_edge(20, 2, 3);
    env.add_edge(10, 1, 2);
    env.add_edge(11, 2, 1);
    const PhysicalEnvironment::Node* n1 = env.node(1);
    CHECK(n1->out_edges[0]->target->id == 2);
    CHECK(env.node(2)->out_edges.size() == 2);  // 2 -> 3 and 2 -> 1
    CHECK(n1->out_edges[0]->target->out_edges[0]->target == env.node(3));
}

}  // namespace

int main() {
    RUN(test_add_node_then_add_edge);
    return test_report();
}
