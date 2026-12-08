#ifndef TESTS_STRUCTURES_META_AGENT_TEST_ENVIRONMENT_HPP
#define TESTS_STRUCTURES_META_AGENT_TEST_ENVIRONMENT_HPP

#include "Structures/meta_agent.hpp"
#include "Structures/physical_environment.hpp"

// Footway 1<->2, road 2->3->5, rail 3<->4; parkings on 2 and 3. Edge ids reuse node ids, as in the graph.
inline geospatial::PhysicalEnvironment test_environment() {
    geospatial::PhysicalEnvironment environment;
    environment.add_node(1, 35.680, 139.760);
    environment.add_node(2, 35.681, 139.761).tags = {{"amenity", "parking"}};
    environment.add_node(3, 35.682, 139.762).tags = {{"amenity", "parking"}};
    environment.add_node(4, 35.683, 139.763);
    environment.add_node(5, 35.684, 139.764);
    environment.add_edge(1, 1, 2).tags = {{"highway", "footway"}};
    environment.add_edge(2, 2, 1).tags = {{"highway", "footway"}};
    environment.add_edge(3, 2, 3).tags = {{"highway", "primary"}};
    environment.add_edge(4, 3, 4).tags = {{"railway", "rail"}};
    environment.add_edge(5, 4, 3).tags = {{"railway", "rail"}};
    environment.add_edge(6, 3, 5).tags = {{"highway", "primary"}};
    return environment;
}

inline geospatial::MetaAgent user_at(geospatial::GeoId node, geospatial::AgentId id = 1) {
    return geospatial::MetaAgent(id, "user", "user", {1.3, {"highway=footway"}, {}, 0}, node);
}

inline geospatial::MetaAgent car_at(geospatial::GeoId node) {
    return geospatial::MetaAgent(2, "car", "car", {20.0, {"highway=primary"}, {"amenity=parking"}, 1}, node);
}

inline geospatial::MetaAgent train_at(geospatial::GeoId node) {
    return geospatial::MetaAgent(3, "train", "train", {25.0, {"railway=rail"}, {"*"}, 1}, node);
}

#endif  // TESTS_STRUCTURES_META_AGENT_TEST_ENVIRONMENT_HPP
