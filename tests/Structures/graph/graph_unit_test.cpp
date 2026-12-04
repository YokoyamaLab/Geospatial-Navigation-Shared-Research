// Unit tests: one block per function of graph.cpp.
#include "Structures/graph.hpp"
#include "test_support.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace geospatial;

namespace {

void test_add_node() {
    Graph g;
    OsmData osm;
    osm.osm_id = 42;
    osm.tags["amenity"] = "parking";
    const GeoId a = g.add_node(35.68, 139.76, osm);
    CHECK(a == 0);  // first node: id 0
    CHECK(g.nodes().size() == 1);
    CHECK(g.node(a)->lat == 35.68 && g.node(a)->lon == 139.76);
    CHECK(g.node(a)->osm.tags.at("amenity") == "parking");

    const GeoId b = g.add_node(35.68, 139.76);
    CHECK(b == 1);  // next node: next id
}

void test_add_edge() {
    Graph g;
    const GeoId a = g.add_node(35.680, 139.760);
    const GeoId b = g.add_node(35.681, 139.761);
    const GeoId e1 = g.add_edge(a, b, 150.0, 7);
    const GeoId e2 = g.add_edge(a, b, 150.0, 7);
    CHECK(e1 == 0 && e2 == 1);  // edges have their own counter
    CHECK(g.edge(e1)->target == g.node(b));  // direct pointer to the target
    CHECK(g.edge(e1)->osm_way_id == 7);
    CHECK(g.node(a)->out_edges[0] == g.edge(e1) && g.node(a)->out_edges[1] == g.edge(e2));
    CHECK(g.edge(e1)->length_m == 150.0);
    CHECK(g.node(a)->out_edges.size() == 2);
    CHECK(g.node(b)->out_edges.empty());
    CHECK_THROWS(g.add_edge(a, a + 1000), std::out_of_range);
}

void test_remove_edge() {
    Graph g;
    const GeoId a = g.add_node(35.680, 139.760);
    const GeoId b = g.add_node(35.681, 139.761);
    const GeoId ab = g.add_edge(a, b, 150.0);
    const GeoId ab2 = g.add_edge(a, b, 160.0);
    const Edge* kept = g.edge(ab2);
    g.remove_edge(a, ab);
    CHECK(g.edge(ab) == nullptr && g.edges().size() == 1);
    CHECK(g.node(a)->out_edges.size() == 1 && g.node(a)->out_edges[0] == kept);  // other pointers still valid
    CHECK(g.node(b) != nullptr);                                                  // nodes are kept
    CHECK_THROWS(g.remove_edge(b, ab2), std::out_of_range);                       // not an out edge of b
    CHECK_THROWS(g.remove_edge(a, ab), std::out_of_range);                        // already removed
}

void test_copy_and_move() {
    static_assert(!std::is_copy_constructible_v<Graph>, "a copy would keep dangling pointers");
    static_assert(!std::is_copy_assignable_v<Graph>, "a copy would keep dangling pointers");
    Graph g;
    const GeoId a = g.add_node(35.680, 139.760);
    const GeoId b = g.add_node(35.681, 139.761);
    const GeoId e = g.add_edge(a, b);
    Graph moved = std::move(g);  // elements keep their addresses
    CHECK(moved.edge(e)->target == moved.node(b));
    CHECK(moved.node(a)->out_edges[0] == moved.edge(e));
}

void test_node_and_edge() {
    Graph g;
    const GeoId a = g.add_node(10.0, 10.0);
    const GeoId b = g.add_node(10.1, 10.1);
    const GeoId e = g.add_edge(a, b);
    CHECK(g.node(a) != nullptr && g.node(a)->id == a);
    CHECK(g.node(99) == nullptr);  // unknown node
    CHECK(g.edge(e) != nullptr && g.edge(e)->id == e);
    CHECK(g.edge(99) == nullptr);  // unknown edge
    g.node(a)->osm.tags["name"] = "x";  // non-const access can modify
    const Graph& cg = g;                // const access reads the same elements
    CHECK(cg.node(a) == g.node(a) && cg.node(a)->osm.tags.at("name") == "x");
    CHECK(cg.edge(e) == g.edge(e));
}

void test_nodes_and_edges() {
    Graph g;
    const GeoId a = g.add_node(10.0, 10.0);
    const GeoId b = g.add_node(10.1, 10.1);
    g.add_node(10.2, 10.2);
    g.add_edge(a, b);
    g.add_edge(b, a);
    CHECK(g.nodes().size() == 3 && g.edges().size() == 2);
    GeoId expected = 0;
    for (const auto& [id, n] : g.nodes()) CHECK(id == expected++ && n.id == id);  // sorted by id
}

void test_way_of() {
    Graph g;
    const GeoId a = g.add_node(35.680, 139.760);
    const GeoId b = g.add_node(35.681, 139.761);
    const GeoId known = g.add_edge(a, b, 1.0, 10);
    const GeoId unknown = g.add_edge(b, a, 1.0, 11);
    g.ways[10].osm.tags["highway"] = "residential";
    CHECK(g.way_of(known) != nullptr);
    CHECK(g.way_of(known)->osm.tags.at("highway") == "residential");
    CHECK(g.way_of(unknown) == nullptr);
    CHECK(g.way_of(999) == nullptr);  // unknown edge
}

}  // namespace

int main() {
    RUN(test_add_node);
    RUN(test_add_edge);
    RUN(test_remove_edge);
    RUN(test_copy_and_move);
    RUN(test_node_and_edge);
    RUN(test_nodes_and_edges);
    RUN(test_way_of);
    return test_report();
}
