#ifndef STRUCTURES_GRAPH_HPP
#define STRUCTURES_GRAPH_HPP

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

// Directed graph holding every OSM datum attached to its nodes and edges.
// Nodes and edges are keyed by their id.
// Links between elements are direct pointers (fast traversal); each element carries its own id.
// Pointers stay valid because std::map never moves its elements; only remove_edge erases, and only its edge.

namespace geospatial {

using GeoId = std::uint64_t;  // id of a node or an edge: 0, 1, 2... given by the graph

// OSM metadata of one element; fields missing from the source file stay 0 or empty.
struct OsmMeta {
    std::uint32_t version = 0;
    std::int64_t changeset = 0;
    std::int64_t timestamp = 0;  // seconds since 1970-01-01 UTC
    std::int64_t uid = 0;
    std::string user;
    bool visible = true;
};

// Membership of an element in one OSM relation.
struct OsmMembership {
    std::int64_t relation_id = 0;
    std::string role;
};

// Everything OSM says about one element.
struct OsmData {
    std::int64_t osm_id = 0;
    std::map<std::string, std::string> tags;
    OsmMeta meta;
    std::vector<OsmMembership> relations;
};

struct Edge;  // declared ahead: Node points to Edge, which is defined just below

struct Node {
    GeoId id = 0;
    std::vector<const Edge*> out_edges;  // incident edges (this node is their source); id: edge->id
    double lat = 0.0;
    double lon = 0.0;
    OsmData osm;
};

// One segment of an OSM way, in one direction.
struct Edge {
    GeoId id = 0;
    const Node* target = nullptr;  // the single incident node stored: it gives the direction
    double length_m = 0.0;         // computed from the two nodes (OSM stores no length)
    std::int64_t osm_way_id = 0;   // key in Graph::ways, where the way's OSM data is kept once
};

// One OSM way, stored once and shared by all the edges built from it.
struct OsmWay {
    OsmData osm;
    std::vector<std::int64_t> node_refs;  // OSM node ids, in way order
    std::vector<GeoId> edges;             // edges built from this way
};

// One member of an OSM relation.
struct OsmMember {
    char type = 'n';  // 'n' node, 'w' way, 'r' relation
    std::int64_t ref = 0;
    std::string role;
};

// One OSM relation.
struct OsmRelation {
    OsmData osm;
    std::vector<OsmMember> members;
};

class Graph {
public:
    Graph() = default;
    // Not copyable: a copy would keep pointers to the original's nodes and edges.
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    // Movable: moving a std::map keeps its elements at the same addresses.
    Graph(Graph&&) = default;
    Graph& operator=(Graph&&) = default;

    // Adds a node at (lat, lon) and returns its new id.
    GeoId add_node(double lat, double lon, OsmData osm = {});

    // Adds the edge source -> target and returns its new id; throws if a node is unknown.
    GeoId add_edge(GeoId source, GeoId target, double length_m = 0.0, std::int64_t osm_way_id = 0);

    // Removes the edge `edge` from the graph and from the out_edges of `source`; throws if it is not an out edge of `source`.
    void remove_edge(GeoId source, GeoId edge);

    // Returns the node with this id, or nullptr.
    const Node* node(GeoId id) const;
    Node* node(GeoId id);

    // Returns the edge with this id, or nullptr.
    const Edge* edge(GeoId id) const;
    Edge* edge(GeoId id);

    // Returns the OSM way an edge was built from, or nullptr.
    const OsmWay* way_of(GeoId edge_id) const;

    // Returns all nodes, sorted by id.
    const std::map<GeoId, Node>& nodes() const { return nodes_; }

    // Returns all edges, sorted by id.
    const std::map<GeoId, Edge>& edges() const { return edges_; }

    // OSM ways and relations, keyed by OSM id (plain tables, no invariant to protect).
    std::unordered_map<std::int64_t, OsmWay> ways;
    std::unordered_map<std::int64_t, OsmRelation> relations;

private:
    std::map<GeoId, Node> nodes_;
    std::map<GeoId, Edge> edges_;
    GeoId next_node_id_ = 0;  // id of the next node added
    GeoId next_edge_id_ = 0;  // id of the next edge added
};

}  // namespace geospatial

#endif  // STRUCTURES_GRAPH_HPP
