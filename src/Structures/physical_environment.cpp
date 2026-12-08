#include "Structures/physical_environment.hpp"

#include <stdexcept>

namespace geospatial {

// Adds the node `id` at (lat, lon) and returns it; throws if the id is taken.
PhysicalEnvironment::Node& PhysicalEnvironment::add_node(GeoId id, double lat, double lon) {
    auto [it, added] = nodes_.try_emplace(id);
    if (!added) throw std::invalid_argument("PhysicalEnvironment::add_node: id already taken");
    Node& n = it->second;
    n.id = id;
    n.lat = lat;
    n.lon = lon;
    return n;
}

// Adds the edge `id` source -> target and returns it; throws if the id is taken or a node is unknown.
PhysicalEnvironment::Edge& PhysicalEnvironment::add_edge(GeoId id, GeoId source, GeoId target) {
    auto src = nodes_.find(source);
    auto dst = nodes_.find(target);
    if (src == nodes_.end() || dst == nodes_.end())
        throw std::out_of_range("PhysicalEnvironment::add_edge: unknown source or target node");
    auto [it, added] = edges_.try_emplace(id);
    if (!added) throw std::invalid_argument("PhysicalEnvironment::add_edge: id already taken");
    Edge& e = it->second;
    e.id = id;
    e.target = &dst->second;
    src->second.out_edges.push_back(&e);
    return e;
}

// Returns the node with this id, or nullptr.
const PhysicalEnvironment::Node* PhysicalEnvironment::node(GeoId id) const {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

// Returns the edge with this id, or nullptr.
const PhysicalEnvironment::Edge* PhysicalEnvironment::edge(GeoId id) const {
    auto it = edges_.find(id);
    return it == edges_.end() ? nullptr : &it->second;
}

PhysicalEnvironment::Node* PhysicalEnvironment::node(GeoId id) {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

PhysicalEnvironment::Edge* PhysicalEnvironment::edge(GeoId id) {
    auto it = edges_.find(id);
    return it == edges_.end() ? nullptr : &it->second;
}

}  // namespace geospatial
