// Unit tests: one block per function of physical_environment_translator.cpp.
#include "GIS/physical_environment_translator.hpp"
#include "GIS/physical_environment_translator/pe_test_graph.hpp"
#include "test_support.hpp"

using namespace geospatial;

namespace {

void test_in_area() {
    const PhysicalEnvironmentSettings s = pe_test_settings();
    Node n;
    n.lat = 35.6;
    n.lon = 139.7;
    CHECK(in_area(n, s));
    n.lat = 35.5;  // on the bound: inside
    CHECK(in_area(n, s));
    n.lat = 36.5;
    CHECK(!in_area(n, s));
    n.lat = 35.6;
    n.lon = 140.1;
    CHECK(!in_area(n, s));
}

void test_has_tag() {
    const Tags tags = {{"highway", "residential"}, {"maxspeed", "30"}};
    CHECK(has_tag(tags, {"railway=rail", "highway=residential"}));
    CHECK(!has_tag(tags, {"highway=primary"}));  // same key, other value
    CHECK(!has_tag(tags, {"amenity=parking"}));  // key missing
    CHECK(!has_tag(tags, {}));                   // nothing asked: nothing kept
}

void test_select_tags() {
    const Tags tags = {{"highway", "residential"}, {"maxspeed", "30"}, {"name", "X"}};
    CHECK((select_tags(tags, {"maxspeed", "oneway"}) == Tags{{"maxspeed", "30"}}));  // oneway missing: skipped
    CHECK(select_tags(tags, {"*"}) == tags);
    CHECK(select_tags(tags, {}).empty());
}

void test_keep_edge() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironmentSettings s = pe_test_settings();
    const Node& n0 = *g.node(0);
    const Node& n1 = *g.node(1);
    CHECK(keep_edge(g, n0, *g.edge(g.ways.at(100).edges[0]), s));   // residential, in the area
    CHECK(keep_edge(g, n1, *g.edge(g.ways.at(101).edges[0]), s));   // rail
    CHECK(!keep_edge(g, n1, *g.edge(g.ways.at(102).edges[0]), s));  // target outside the area
    CHECK(!keep_edge(g, *g.node(2), *g.edge(g.ways.at(103).edges[0]), s));  // river: not asked
    CHECK(!keep_edge(g, n0, *g.edge(8), s));                                 // way not in the graph
}

void test_keep_node() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironmentSettings s = pe_test_settings();
    CHECK(keep_node(*g.node(2), s));   // parking
    CHECK(!keep_node(*g.node(4), s));  // bench: not asked
    CHECK(!keep_node(*g.node(0), s));  // no asked tag
    PhysicalEnvironmentSettings far = s;
    far.max_lat = 35.615;
    CHECK(!keep_node(*g.node(2), far));  // parking, but outside the area
}

void test_copy_node() {
    const Graph g = pe_test_graph();
    PhysicalEnvironmentSettings s = pe_test_settings();
    PhysicalEnvironment env;
    copy_node(*g.node(0), s, env);
    const PhysicalEnvironment::Node* n = env.node(0);
    CHECK(n != nullptr && n->lat == 35.60 && n->lon == 139.70 && n->osm_id == 1);
    CHECK(n->tags.size() == 2 && n->relations.size() == 1);
    copy_node(*g.node(0), s, env);  // already there: nothing changes
    CHECK(env.nodes().size() == 1);

    PhysicalEnvironmentSettings none;  // nothing asked: only the id
    copy_node(*g.node(1), none, env);
    const PhysicalEnvironment::Node* m = env.node(1);
    CHECK(m->lat == 0.0 && m->lon == 0.0 && m->osm_id == 0 && m->tags.empty() && m->relations.empty());
}

void test_copy_edge() {
    const Graph g = pe_test_graph();
    const PhysicalEnvironmentSettings s = pe_test_settings();
    PhysicalEnvironment env;
    const GeoId e01 = g.ways.at(100).edges[0];
    copy_edge(g, *g.node(0), *g.edge(e01), s, env);
    const PhysicalEnvironment::Edge* e = env.edge(e01);
    CHECK(env.nodes().size() == 2 && e != nullptr && e->target == env.node(1));
    CHECK(env.node(0)->out_edges.size() == 1 && env.node(0)->out_edges[0] == e);
    CHECK(e->length_m == 200.0 && e->osm_way_id == 100);
    CHECK((e->tags == Tags{{"maxspeed", "30"}, {"oneway", "yes"}}));  // the way's tags, asked keys only
    CHECK(e->relations.size() == 1 && e->relations[0].relation_id == 6);

    PhysicalEnvironment bare;
    copy_edge(g, *g.node(0), *g.edge(8), PhysicalEnvironmentSettings{}, bare);  // nothing asked, no way
    CHECK(bare.edge(8)->length_m == 0.0 && bare.edge(8)->osm_way_id == 0 && bare.edge(8)->tags.empty());
}

}  // namespace

int main() {
    RUN(test_in_area);
    RUN(test_has_tag);
    RUN(test_select_tags);
    RUN(test_keep_edge);
    RUN(test_keep_node);
    RUN(test_copy_node);
    RUN(test_copy_edge);
    return test_report();
}
