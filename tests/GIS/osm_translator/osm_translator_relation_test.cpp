// Relation tests: pairs of functions of osm_translator.cpp working together, on in-memory OSM objects.
#include "GIS/osm_translator.hpp"
#include "test_support.hpp"

#include <osmium/builder/attr.hpp>
#include <osmium/memory/buffer.hpp>
#include <osmium/osm.hpp>

using namespace geospatial;
using namespace osmium::builder::attr;

namespace {

// Returns an empty buffer for test OSM objects.
osmium::memory::Buffer new_buffer() {
    return osmium::memory::Buffer(1024 * 16, osmium::memory::Buffer::auto_grow::yes);
}

// add_osm_node and add_osm_way give add_way_edges its nodes and node list.
void test_add_osm_node_and_way_then_add_way_edges() {
    auto buffer = new_buffer();
    const auto n1 = osmium::builder::add_node(buffer, _id(1), _location(139.760, 35.680));
    const auto n2 = osmium::builder::add_node(buffer, _id(2), _location(139.760, 35.681));
    const auto w = osmium::builder::add_way(buffer, _id(10), _nodes({1, 2}));
    Graph g;
    NodeIndex index;
    add_osm_node(g, buffer.get<osmium::Node>(n1), index);
    add_osm_node(g, buffer.get<osmium::Node>(n2), index);
    add_osm_way(g, buffer.get<osmium::Way>(w));
    const std::vector<GeoId> edges = add_way_edges(g, 10, index);
    CHECK(edges.size() == 2);
    CHECK(g.node(index.at(1))->out_edges.front()->target == g.node(index.at(2)));
    CHECK(g.way_of(edges[0]) == &g.ways.at(10));
}

// remove_way_edges then add_way_edges rebuilds a way with another node list, nothing doubled.
void test_remove_way_edges_then_add_way_edges() {
    auto buffer = new_buffer();
    const auto n1 = osmium::builder::add_node(buffer, _id(1), _location(139.760, 35.680));
    const auto n2 = osmium::builder::add_node(buffer, _id(2), _location(139.760, 35.681));
    const auto n3 = osmium::builder::add_node(buffer, _id(3), _location(139.761, 35.681));
    const auto before = osmium::builder::add_way(buffer, _id(10), _nodes({1, 2, 3}));
    const auto after = osmium::builder::add_way(buffer, _id(10), _nodes({1, 3}));
    Graph g;
    NodeIndex index;
    for (auto pos : {n1, n2, n3}) add_osm_node(g, buffer.get<osmium::Node>(pos), index);
    add_osm_way(g, buffer.get<osmium::Way>(before));
    add_way_edges(g, 10, index);
    remove_way_edges(g, 10, index);
    add_osm_way(g, buffer.get<osmium::Way>(after));
    add_way_edges(g, 10, index);
    CHECK(g.edges().size() == 2 && g.ways.at(10).edges.size() == 2);
    CHECK(g.node(index.at(2))->out_edges.empty());  // node 2 left the way
    CHECK(g.node(index.at(1))->out_edges.size() == 1 && g.node(index.at(1))->out_edges[0]->target == g.node(index.at(3)));
}

// add_osm_node, add_osm_way and add_osm_relation store what attach_memberships links, including a relation in a relation.
void test_add_osm_elements_then_attach_memberships() {
    auto buffer = new_buffer();
    const auto n4 = osmium::builder::add_node(buffer, _id(4), _location(139.762, 35.682));
    const auto w11 = osmium::builder::add_way(buffer, _id(11), _nodes({4}));
    const auto r20 = osmium::builder::add_relation(buffer, _id(20), _member(osmium::item_type::node, 4, "stop"),
                                                   _member(osmium::item_type::way, 11, ""));
    const auto r21 = osmium::builder::add_relation(buffer, _id(21), _member(osmium::item_type::relation, 20, "sub"));
    Graph g;
    NodeIndex index;
    add_osm_node(g, buffer.get<osmium::Node>(n4), index);
    add_osm_way(g, buffer.get<osmium::Way>(w11));
    add_osm_relation(g, buffer.get<osmium::Relation>(r20));
    add_osm_relation(g, buffer.get<osmium::Relation>(r21));
    attach_memberships(g, 20, index);
    attach_memberships(g, 21, index);
    CHECK(g.node(index.at(4))->osm.relations.size() == 1);
    CHECK(g.ways.at(11).osm.relations.size() == 1 && g.ways.at(11).osm.relations[0].relation_id == 20);
    CHECK(g.relations.at(20).osm.relations.size() == 1 && g.relations.at(20).osm.relations[0].relation_id == 21);
}

// detach_memberships then attach_memberships moves a relation to its new members, nothing doubled.
void test_detach_memberships_then_attach_memberships() {
    auto buffer = new_buffer();
    const auto n1 = osmium::builder::add_node(buffer, _id(1), _location(139.760, 35.680));
    const auto n4 = osmium::builder::add_node(buffer, _id(4), _location(139.762, 35.682));
    const auto before = osmium::builder::add_relation(buffer, _id(20), _member(osmium::item_type::node, 4, "stop"));
    const auto after = osmium::builder::add_relation(buffer, _id(20), _member(osmium::item_type::node, 1, "stop"));
    Graph g;
    NodeIndex index;
    add_osm_node(g, buffer.get<osmium::Node>(n1), index);
    add_osm_node(g, buffer.get<osmium::Node>(n4), index);
    add_osm_relation(g, buffer.get<osmium::Relation>(before));
    attach_memberships(g, 20, index);
    detach_memberships(g, 20, index);
    add_osm_relation(g, buffer.get<osmium::Relation>(after));
    attach_memberships(g, 20, index);
    CHECK(g.node(index.at(4))->osm.relations.empty());
    CHECK(g.node(index.at(1))->osm.relations.size() == 1);
}

}  // namespace

int main() {
    RUN(test_add_osm_node_and_way_then_add_way_edges);
    RUN(test_remove_way_edges_then_add_way_edges);
    RUN(test_add_osm_elements_then_attach_memberships);
    RUN(test_detach_memberships_then_attach_memberships);
    return test_report();
}
