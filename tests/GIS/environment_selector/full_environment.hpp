#ifndef TESTS_GIS_ENVIRONMENT_SELECTOR_FULL_ENVIRONMENT_HPP
#define TESTS_GIS_ENVIRONMENT_SELECTOR_FULL_ENVIRONMENT_HPP

#include <cstdint>
#include <map>
#include <string>

#include "Structures/physical_environment.hpp"

// Full physical environment of the test (every field filled), ids as in a graph:
//   nodes 1, 2, 3, 4; node 5 is a parking and node 6 a building, both on no edge
//   edges 10: 1->2 and 11: 2->1 (highway=primary, maxspeed=50), 12: 2->3 (highway=residential),
//   13: 3->4 (highway=footway)
inline geospatial::PhysicalEnvironment full_environment() {
    using namespace geospatial;
    PhysicalEnvironment environment;
    for (GeoId id = 1; id <= 6; ++id) {
        PhysicalEnvironment::Node& node =
            environment.add_node(id, 35.0 + static_cast<double>(id), 139.0 + static_cast<double>(id));
        node.osm_id = static_cast<std::int64_t>(100 + id);
        node.tags = {{"name", "node " + std::to_string(id)}};
        if (id == 5) node.tags["amenity"] = "parking";
        if (id == 6) node.tags["building"] = "yes";
        node.relations = {OsmMembership{7, "stop"}};
    }

    const std::map<std::string, std::string> primary{{"highway", "primary"}, {"maxspeed", "50"}};
    const GeoId edges[4][3] = {{10, 1, 2}, {11, 2, 1}, {12, 2, 3}, {13, 3, 4}};
    const std::map<std::string, std::string> tags[4] = {primary, primary, {{"highway", "residential"}}, {{"highway", "footway"}}};
    for (int i = 0; i < 4; ++i) {
        PhysicalEnvironment::Edge& edge = environment.add_edge(edges[i][0], edges[i][1], edges[i][2]);
        edge.length_m = 150.0;
        edge.osm_way_id = 900;
        edge.tags = tags[i];
        edge.relations = {OsmMembership{8, ""}};
    }
    return environment;
}

#endif  // TESTS_GIS_ENVIRONMENT_SELECTOR_FULL_ENVIRONMENT_HPP
