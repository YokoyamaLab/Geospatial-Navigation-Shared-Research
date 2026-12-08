// Function tests: one block per function of osm_translator.cpp, each on its own in-memory data.
// Run one function only: osm_translator_unit_test <function name> (an unknown name fails)
#include "GIS/osm_translator.hpp"
#include "test_support.hpp"

#include <osmium/builder/attr.hpp>
#include <osmium/memory/buffer.hpp>
#include <osmium/osm.hpp>

#include <cmath>
#include <iostream>
#include <map>
#include <string>

using namespace geospatial;
using namespace osmium::builder::attr;

namespace {

// Returns an empty buffer for test OSM objects.
osmium::memory::Buffer new_buffer() {
    return osmium::memory::Buffer(1024 * 16, osmium::memory::Buffer::auto_grow::yes);
}

void test_in_box() {
    const Box station{35.675, 139.76, 35.69, 139.775};
    CHECK(in_box(station, 35.68, 139.77));
    CHECK(in_box(station, 35.675, 139.76) && in_box(station, 35.69, 139.775));  // borders included
    CHECK(!in_box(station, 35.6749, 139.77) && !in_box(station, 35.6901, 139.77));  // south, north
    CHECK(!in_box(station, 35.68, 139.7599) && !in_box(station, 35.68, 139.7751));  // west, east
    CHECK(in_box(Box{}, -90.0, -180.0) && in_box(Box{}, 90.0, 180.0));              // default: whole Earth
}

void test_has_indexed_node() {
    auto buffer = new_buffer();
    const auto inside = osmium::builder::add_way(buffer, _id(10), _nodes({98, 1, 99}));
    const auto outside = osmium::builder::add_way(buffer, _id(11), _nodes({98, 99}));
    const auto empty = osmium::builder::add_way(buffer, _id(12));
    const NodeIndex index{{1, 0}};
    CHECK(has_indexed_node(buffer.get<osmium::Way>(inside), index));
    CHECK(!has_indexed_node(buffer.get<osmium::Way>(outside), index));
    CHECK(!has_indexed_node(buffer.get<osmium::Way>(empty), index));
}

void test_missing_neighbours() {
    const NodeIndex index{{1, 0}, {2, 1}};
    OsmWay way;
    CHECK(missing_neighbours(way, index).empty());
    way.node_refs = {1, 2};
    CHECK(missing_neighbours(way, index).empty());
    way.node_refs = {97, 98, 1, 2, 99, 100};
    CHECK(missing_neighbours(way, index) == (std::vector<std::int64_t>{98, 99}));  // not 97 nor 100: not directly linked
    way.node_refs = {97, 98};
    CHECK(missing_neighbours(way, index).empty());
}

void test_to_osm_data() {
    auto buffer = new_buffer();
    const auto pos = osmium::builder::add_node(buffer, _id(4), _version(2), _cid(101), _uid(8), _user("bob"),
                                               _timestamp(osmium::Timestamp(1767225600)), _location(139.762, 35.682),
                                               _tag("amenity", "parking"));
    const OsmData d = to_osm_data(buffer.get<osmium::Node>(pos));
    CHECK(d.osm_id == 4);
    CHECK(d.tags.at("amenity") == "parking");
    CHECK(d.meta.version == 2 && d.meta.changeset == 101 && d.meta.uid == 8 && d.meta.user == "bob");
    CHECK(d.meta.timestamp == 1767225600);
    CHECK(d.meta.visible);
}

void test_haversine_m() {
    CHECK(haversine_m(35.68, 139.76, 35.68, 139.76) == 0.0);
    CHECK(std::abs(haversine_m(35.680, 139.76, 35.681, 139.76) - 111.195) < 0.01);  // 1/1000 degree of latitude
    CHECK(haversine_m(35.68, 139.76, 35.69, 139.77) == haversine_m(35.69, 139.77, 35.68, 139.76));
    CHECK(std::abs(haversine_m(0.0, 0.0, 0.0, 180.0) - 20015114.4) < 1.0);  // antipode: half the circumference, not NaN
}

void test_index_osm_nodes() {
    Graph g;
    OsmData osm;
    osm.osm_id = 42;
    const GeoId a = g.add_node(35.68, 139.76, osm);
    g.add_node(35.69, 139.77);  // osm_id 0: not from OSM
    const NodeIndex index = index_osm_nodes(g);
    CHECK(index.size() == 1 && index.at(42) == a);
}

void test_add_osm_node() {
    auto buffer = new_buffer();
    const auto located = osmium::builder::add_node(buffer, _id(1), _location(139.76, 35.68));
    const auto no_location = osmium::builder::add_node(buffer, _id(2));
    const auto moved = osmium::builder::add_node(buffer, _id(1), _location(139.77, 35.69), _tag("name", "A"));
    Graph g;
    NodeIndex index;
    add_osm_node(g, buffer.get<osmium::Node>(located), index);
    add_osm_node(g, buffer.get<osmium::Node>(no_location), index);
    CHECK(g.nodes().size() == 1 && index.size() == 1);
    const GeoId id = index.at(1);
    g.node(id)->osm.relations.push_back({20, "stop"});
    add_osm_node(g, buffer.get<osmium::Node>(moved), index);  // same OSM id: overwritten
    const Node* n = g.node(id);
    CHECK(g.nodes().size() == 1 && index.at(1) == id);
    CHECK(std::abs(n->lat - 35.69) < 1e-7 && std::abs(n->lon - 139.77) < 1e-7);
    CHECK(n->osm.tags.at("name") == "A");
    CHECK(n->osm.relations.size() == 1);  // memberships kept
}

void test_add_osm_way() {
    auto buffer = new_buffer();
    const auto first = osmium::builder::add_way(buffer, _id(10), _nodes({1, 2, 3}), _tag("highway", "residential"));
    const auto second = osmium::builder::add_way(buffer, _id(10), _nodes({1, 3}), _tag("highway", "primary"));
    Graph g;
    add_osm_way(g, buffer.get<osmium::Way>(first));
    CHECK((g.ways.at(10).node_refs == std::vector<std::int64_t>{1, 2, 3}));
    CHECK(g.ways.at(10).osm.tags.at("highway") == "residential");
    CHECK(g.ways.at(10).edges.empty());
    g.ways.at(10).osm.relations.push_back({20, ""});
    add_osm_way(g, buffer.get<osmium::Way>(second));  // same id: overwritten
    CHECK((g.ways.at(10).node_refs == std::vector<std::int64_t>{1, 3}));
    CHECK(g.ways.at(10).osm.tags.at("highway") == "primary");
    CHECK(g.ways.at(10).osm.relations.size() == 1);  // memberships kept
}

void test_remove_way_edges() {
    Graph g;
    NodeIndex index;
    index[1] = g.add_node(35.680, 139.76);
    index[2] = g.add_node(35.681, 139.76);
    g.ways[10].node_refs = {1, 2};
    g.ways[10].edges = {g.add_edge(index[1], index[2], 1.0, 10), g.add_edge(index[2], index[1], 1.0, 10)};
    const GeoId other = g.add_edge(index[1], index[2], 1.0, 11);  // edge of another way: kept
    remove_way_edges(g, 10, index);
    CHECK(g.edges().size() == 1 && g.edge(other) != nullptr);
    CHECK(g.ways.at(10).edges.empty());
    CHECK(g.node(index[1])->out_edges.size() == 1 && g.node(index[2])->out_edges.empty());
}

void test_add_way_edges() {
    Graph g;
    NodeIndex index;
    index[1] = g.add_node(35.680, 139.76);
    index[2] = g.add_node(35.681, 139.76);
    index[3] = g.add_node(35.681, 139.761);
    g.ways[10].node_refs = {1, 2, 3, 99};  // 99: not in the file
    const std::vector<GeoId> added = add_way_edges(g, 10, index);
    CHECK(added.size() == 4);  // 2 known segments x 2 directions
    CHECK(g.ways.at(10).edges == added);
    const Edge* forward = g.edge(added[0]);
    const Edge* backward = g.edge(added[1]);
    CHECK(forward->target == g.node(index[2]) && backward->target == g.node(index[1]));
    CHECK(std::abs(forward->length_m - 111.195) < 0.01 && forward->length_m == backward->length_m);
    CHECK(forward->osm_way_id == 10);
    g.ways[12].node_refs = {1, 99, 2, 3};  // missing node in the middle: only 2-3 is kept
    CHECK(add_way_edges(g, 12, index).size() == 2);
}

void test_add_osm_relation() {
    auto buffer = new_buffer();
    const auto first = osmium::builder::add_relation(
        buffer, _id(20), _member(osmium::item_type::node, 4, "stop"), _member(osmium::item_type::way, 11, ""),
        _member(osmium::item_type::relation, 21, "sub"), _tag("type", "route"));
    const auto second = osmium::builder::add_relation(buffer, _id(20), _member(osmium::item_type::node, 1, "stop"),
                                                      _tag("type", "route"), _tag("name", "R"));
    Graph g;
    add_osm_relation(g, buffer.get<osmium::Relation>(first));
    const OsmRelation& r = g.relations.at(20);
    CHECK(r.members.size() == 3);
    CHECK(r.members[0].type == 'n' && r.members[0].ref == 4 && r.members[0].role == "stop");
    CHECK(r.members[1].type == 'w' && r.members[2].type == 'r');
    g.relations.at(20).osm.relations.push_back({21, "sub"});
    add_osm_relation(g, buffer.get<osmium::Relation>(second));  // same id: overwritten
    CHECK(r.members.size() == 1 && r.members[0].ref == 1);
    CHECK(r.osm.tags.at("name") == "R");
    CHECK(r.osm.relations.size() == 1);  // memberships kept
}

void test_detach_memberships() {
    Graph g;
    NodeIndex index;
    index[4] = g.add_node(35.682, 139.762);
    g.node(index[4])->osm.relations = {{20, "stop"}, {30, "stop"}};
    g.ways[11].osm.relations = {{20, ""}};
    g.relations[20].members = {{'n', 4, "stop"}, {'w', 11, ""}, {'n', 99, "missing"}};
    detach_memberships(g, 20, index);
    CHECK(g.node(index[4])->osm.relations.size() == 1 && g.node(index[4])->osm.relations[0].relation_id == 30);
    CHECK(g.ways.at(11).osm.relations.empty());
}

void test_attach_memberships() {
    Graph g;
    NodeIndex index;
    index[4] = g.add_node(35.682, 139.762);
    g.ways[11];
    g.relations[20].members = {{'n', 4, "stop"}, {'w', 11, ""}, {'n', 99, "missing"}};
    g.relations[21].members = {{'r', 20, "sub"}};
    attach_memberships(g, 20, index);
    attach_memberships(g, 21, index);
    const auto& node_rel = g.node(index[4])->osm.relations;
    CHECK(node_rel.size() == 1 && node_rel[0].relation_id == 20 && node_rel[0].role == "stop");
    CHECK(g.ways.at(11).osm.relations.size() == 1 && g.ways.at(11).osm.relations[0].relation_id == 20);
    CHECK(g.relations.at(20).osm.relations.size() == 1 && g.relations.at(20).osm.relations[0].role == "sub");
}

}  // namespace

int main(int argc, char** argv) {
    const std::map<std::string, void (*)()> tests = {
        {"in_box", test_in_box},
        {"has_indexed_node", test_has_indexed_node},
        {"missing_neighbours", test_missing_neighbours},
        {"to_osm_data", test_to_osm_data},
        {"haversine_m", test_haversine_m},
        {"index_osm_nodes", test_index_osm_nodes},
        {"add_osm_node", test_add_osm_node},
        {"add_osm_way", test_add_osm_way},
        {"remove_way_edges", test_remove_way_edges},
        {"add_way_edges", test_add_way_edges},
        {"add_osm_relation", test_add_osm_relation},
        {"detach_memberships", test_detach_memberships},
        {"attach_memberships", test_attach_memberships}};
    if (argc > 1 && tests.count(argv[1]) == 0) {
        std::cerr << "unknown test: " << argv[1] << "\n";
        return 2;
    }
    for (const auto& [name, test] : tests) {
        if (argc > 1 && name != argv[1]) continue;
        std::cout << "[run] " << name << "\n";
        test();
    }
    return test_report();
}
