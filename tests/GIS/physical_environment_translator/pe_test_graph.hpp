#ifndef TESTS_GIS_PE_TEST_GRAPH_HPP
#define TESTS_GIS_PE_TEST_GRAPH_HPP

#include "Readers/physical_environment_reader.hpp"
#include "Structures/graph.hpp"

#include <tuple>

// Small graph for the tests of the physical environment translator (area: 35.5-36.0 N, 139.5-140.0 E):
//   nodes 0, 1, 2, 4, 5 in the area; node 3 outside; nodes 2 and 5 have amenity=parking, node 4 amenity=bench;
//   node 5 is on no edge
//   way 100 highway=residential (maxspeed, oneway): 0 <-> 1     way 101 railway=rail: 1 <-> 2
//   way 102 highway=residential: 1 <-> 3 (3 outside)            way 103 waterway=river: 2 <-> 4
//   edge 0 -> 2 of way 999, which is not in the graph
inline geospatial::Graph pe_test_graph() {
    using namespace geospatial;
    Graph g;
    OsmData a;
    a.osm_id = 1;
    a.tags = {{"highway", "traffic_signals"}, {"name", "A"}};
    a.relations = {OsmMembership{5, "stop"}};
    g.add_node(35.60, 139.70, a);
    OsmData b;
    b.osm_id = 2;
    g.add_node(35.61, 139.71, b);
    OsmData c;
    c.osm_id = 3;
    c.tags = {{"amenity", "parking"}, {"name", "P"}};
    g.add_node(35.62, 139.72, c);
    OsmData d;
    d.osm_id = 4;
    g.add_node(36.50, 139.70, d);
    OsmData e;
    e.osm_id = 5;
    e.tags = {{"amenity", "bench"}};
    g.add_node(35.63, 139.73, e);
    OsmData f;
    f.osm_id = 6;
    f.tags = {{"amenity", "parking"}};
    g.add_node(35.64, 139.74, f);

    g.ways[100].osm.tags = {{"highway", "residential"}, {"maxspeed", "30"}, {"oneway", "yes"}};
    g.ways[100].osm.relations = {OsmMembership{6, ""}};
    g.ways[101].osm.tags = {{"railway", "rail"}};
    g.ways[102].osm.tags = {{"highway", "residential"}};
    g.ways[103].osm.tags = {{"waterway", "river"}};
    for (auto [way, from, to] : {std::tuple{100, 0, 1}, {101, 1, 2}, {102, 1, 3}, {103, 2, 4}}) {
        g.ways[way].edges.push_back(g.add_edge(from, to, 100.0 + way, way));
        g.ways[way].edges.push_back(g.add_edge(to, from, 100.0 + way, way));
    }
    g.add_edge(0, 2, 5.0, 999);
    return g;
}

// Settings over the area of pe_test_graph, asking for every field.
inline geospatial::PhysicalEnvironmentSettings pe_test_settings() {
    geospatial::PhysicalEnvironmentSettings s;
    s.min_lat = 35.5;
    s.max_lat = 36.0;
    s.min_lon = 139.5;
    s.max_lon = 140.0;
    s.edges = {"highway=residential", "railway=rail"};
    s.nodes = {"amenity=parking"};
    s.edge_length = true;
    s.edge_osm_id = true;
    s.edge_tags = {"maxspeed", "oneway"};
    s.edge_relations = true;
    s.node_position = true;
    s.node_osm_id = true;
    s.node_tags = {"*"};
    s.node_relations = true;
    return s;
}

#endif  // TESTS_GIS_PE_TEST_GRAPH_HPP
