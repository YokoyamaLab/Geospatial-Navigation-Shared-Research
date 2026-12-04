#include "Structures/graph.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace geospatial {

GeoId Graph::add_node(double lat, double lon, OsmData osm) {
    const GeoId id = next_node_id_++;
    Node& n = nodes_[id];
    n.id = id;
    n.lat = lat;
    n.lon = lon;
    n.osm = std::move(osm);
    return id;
}

GeoId Graph::add_edge(GeoId source, GeoId target, double length_m, std::int64_t osm_way_id) {
    Node* src = node(source);
    const Node* dst = node(target);
    if (src == nullptr || dst == nullptr) {
        throw std::out_of_range("Graph::add_edge: unknown source or target node");
    }
    const GeoId id = next_edge_id_++;
    Edge& e = edges_[id];
    e.id = id;
    e.target = dst;
    e.length_m = length_m;
    e.osm_way_id = osm_way_id;
    src->out_edges.push_back(&e);
    return id;
}

// Removes the edge `edge` from the graph and from the out_edges of `source`; throws if it is not an out edge of `source`.
void Graph::remove_edge(GeoId source, GeoId edge) {
    Node* src = node(source);
    const Edge* e = this->edge(edge);
    if (src == nullptr || e == nullptr) throw std::out_of_range("Graph::remove_edge: unknown source node or edge");
    auto it = std::find(src->out_edges.begin(), src->out_edges.end(), e);
    if (it == src->out_edges.end()) throw std::out_of_range("Graph::remove_edge: the edge does not start at source");
    src->out_edges.erase(it);
    edges_.erase(edge);
}

const Node* Graph::node(GeoId id) const {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

Node* Graph::node(GeoId id) {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

const Edge* Graph::edge(GeoId id) const {
    auto it = edges_.find(id);
    return it == edges_.end() ? nullptr : &it->second;
}

Edge* Graph::edge(GeoId id) {
    auto it = edges_.find(id);
    return it == edges_.end() ? nullptr : &it->second;
}

const OsmWay* Graph::way_of(GeoId edge_id) const {
    const Edge* e = edge(edge_id);
    if (e == nullptr) return nullptr;
    auto it = ways.find(e->osm_way_id);
    return it == ways.end() ? nullptr : &it->second;
}

}  // namespace geospatial
