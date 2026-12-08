#ifndef STRUCTURES_PHYSICAL_ENVIRONMENT_HPP
#define STRUCTURES_PHYSICAL_ENVIRONMENT_HPP

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Structures/graph.hpp"
#include "Structures/simulation_ids.hpp"

namespace geospatial {

// Lighter graph of one experiment: the area, then only the nodes, edges and fields the settings ask for
// (src/Readers/physical_environment_reader.hpp), kept by the EnvironmentSelector (src/GIS/environment_selector.hpp).
// Every field exists; a field not asked for stays empty. Ids are those of the Graph.
// Pointers stay valid because std::map never moves its elements and nothing is ever erased.
// Use: environment = EnvironmentSelector(settings).translate(std::move(environment));
class PhysicalEnvironment {
public:
    struct Edge;  // declared ahead: Node points to Edge, which is defined just below

    struct Node {
        GeoId id = 0;
        std::vector<const Edge*> out_edges;  // edges leaving this node
        double lat = 0.0;
        double lon = 0.0;
        std::int64_t osm_id = 0;
        std::map<std::string, std::string> tags;
        std::vector<OsmMembership> relations;
        std::set<AgentId> agents;
        std::set<TaskId> tasks;
    };

    // One segment in one direction; tags and relations are those of its OSM way.
    struct Edge {
        GeoId id = 0;
        const Node* target = nullptr;
        double length_m = 0.0;
        std::int64_t osm_way_id = 0;
        std::map<std::string, std::string> tags;
        std::vector<OsmMembership> relations;
        std::set<AgentId> agents;
    };

    PhysicalEnvironment() = default;
    // Not copyable: a copy would keep pointers to the original's nodes and edges.
    PhysicalEnvironment(const PhysicalEnvironment&) = delete;
    PhysicalEnvironment& operator=(const PhysicalEnvironment&) = delete;
    // Movable: moving a std::map keeps its elements at the same addresses.
    PhysicalEnvironment(PhysicalEnvironment&&) = default;
    PhysicalEnvironment& operator=(PhysicalEnvironment&&) = default;

    // Adds the node `id` at (lat, lon) and returns it; throws if the id is taken.
    Node& add_node(GeoId id, double lat, double lon);

    // Adds the edge `id` source -> target and returns it; throws if the id is taken or a node is unknown.
    Edge& add_edge(GeoId id, GeoId source, GeoId target);

    // Returns the node with this id, or nullptr.
    const Node* node(GeoId id) const;
    Node* node(GeoId id);

    // Returns the edge with this id, or nullptr.
    const Edge* edge(GeoId id) const;
    Edge* edge(GeoId id);

    // Returns all nodes, sorted by id.
    const std::map<GeoId, Node>& nodes() const { return nodes_; }

    // Returns all edges, sorted by id.
    const std::map<GeoId, Edge>& edges() const { return edges_; }

private:
    std::map<GeoId, Node> nodes_;
    std::map<GeoId, Edge> edges_;
};

}  // namespace geospatial

#endif  // STRUCTURES_PHYSICAL_ENVIRONMENT_HPP
