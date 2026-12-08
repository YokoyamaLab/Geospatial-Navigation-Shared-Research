#ifndef TESTS_SAVERS_REGION_TEST_GRAPH_HPP
#define TESTS_SAVERS_REGION_TEST_GRAPH_HPP

#include "Readers/geospatial_region_reader.hpp"
#include "Structures/graph.hpp"

#include <filesystem>
#include <string>

#include <nlohmann/json.hpp>
#include <zlib.h>

// Small graph for the tests of the region saver and loader, with tiles of 40 x 60 minutes:
//   tile 53_139: nodes 101, 102     tile 53_140: node 103     tile 54_139: node 104
//   tile 52_135: node 105 (Osaka), alone: no edge, no way, no relation
//   tile -1_-1: node 106, just south-west of (0, 0): tiles there have negative numbers
//   way 900 = 101 -> 102 -> 103 (both directions), way 901 = 102 -> 104 (one direction) and node 998,
//   which is not in the graph (as at the border of an OSM extract); edge 104 -> 102 belongs to no way
//   relation 7 = way 900 + node 101, relation 8 = relation 7, relation 9 = node 999 (not in the graph),
//   relation 10 = node 104
inline geospatial::Graph region_test_graph() {
    using namespace geospatial;
    Graph graph;
    OsmData a;
    a.osm_id = 101;
    a.tags = {{"highway", "traffic_signals"}};
    a.meta = OsmMeta{3, 55, 1700000000, 42, "taro", true};
    a.relations = {OsmMembership{7, "stop"}};
    const GeoId n101 = graph.add_node(35.68, 139.76, a);
    OsmData b;
    b.osm_id = 102;
    const GeoId n102 = graph.add_node(35.69, 139.77, b);
    OsmData c;
    c.osm_id = 103;
    const GeoId n103 = graph.add_node(35.70, 140.10, c);
    OsmData d;
    d.osm_id = 104;
    const GeoId n104 = graph.add_node(36.10, 139.50, d);
    OsmData e;
    e.osm_id = 105;
    graph.add_node(34.69, 135.50, e);
    OsmData f;
    f.osm_id = 106;
    graph.add_node(-0.1, -0.1, f);

    OsmWay primary;
    primary.osm.osm_id = 900;
    primary.osm.tags = {{"highway", "primary"}, {"maxspeed", "50"}};
    primary.osm.relations = {OsmMembership{7, ""}};
    primary.node_refs = {101, 102, 103};
    primary.edges = {graph.add_edge(n101, n102, 1100.0, 900), graph.add_edge(n102, n101, 1100.0, 900),
                     graph.add_edge(n102, n103, 30000.0, 900), graph.add_edge(n103, n102, 30000.0, 900)};
    graph.ways[900] = primary;
    OsmWay oneway;
    oneway.osm.osm_id = 901;
    oneway.osm.tags = {{"highway", "residential"}, {"oneway", "yes"}};
    oneway.node_refs = {102, 104, 998};
    oneway.edges = {graph.add_edge(n102, n104, 50000.0, 901)};
    graph.ways[901] = oneway;
    graph.add_edge(n104, n102, 50000.0, 0);

    OsmRelation route;
    route.osm.osm_id = 7;
    route.osm.tags = {{"type", "route"}};
    route.osm.relations = {OsmMembership{8, "part"}};
    route.members = {OsmMember{'w', 900, ""}, OsmMember{'n', 101, "stop"}};
    graph.relations[7] = route;
    OsmRelation master;
    master.osm.osm_id = 8;
    master.osm.tags = {{"type", "route_master"}};
    master.members = {OsmMember{'r', 7, "part"}};
    graph.relations[8] = master;
    OsmRelation elsewhere;
    elsewhere.osm.osm_id = 9;
    elsewhere.members = {OsmMember{'n', 999, ""}};
    graph.relations[9] = elsewhere;
    OsmRelation point;
    point.osm.osm_id = 10;
    point.members = {OsmMember{'n', 104, ""}};
    graph.relations[10] = point;
    return graph;
}

// Settings of the geospatial region reader used with region_test_graph(): tiles of 40 x 60 minutes, whole Earth.
inline geospatial::GeospatialRegionSettings region_test_settings() {
    geospatial::GeospatialRegionSettings settings;
    settings.tile_lat_minutes = 40;
    settings.tile_lon_minutes = 60;
    settings.min_lat = -90;
    settings.min_lon = -180;
    settings.max_lat = 90;
    settings.max_lon = 180;
    return settings;
}

// Returns the JSON of a .json.gz tile; fails to parse if the file is missing or not compressed.
inline nlohmann::json read_tile(const std::filesystem::path& file) {
    const gzFile in = gzopen(file.string().c_str(), "rb");
    std::string text;
    for (int c = gzgetc(in); c != -1; c = gzgetc(in)) text += static_cast<char>(c);
    const bool compressed = gzdirect(in) == 0;
    gzclose(in);
    return nlohmann::json::parse(compressed ? text : "");
}

#endif  // TESTS_SAVERS_REGION_TEST_GRAPH_HPP
