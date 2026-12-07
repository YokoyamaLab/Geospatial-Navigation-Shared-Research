#include "GIS/physical_environment_translator.hpp"

#include <utility>

namespace geospatial {

// Returns true if the node is inside the area of the settings (bounds included).
bool in_area(const Node& node, const PhysicalEnvironmentSettings& settings) {
    return node.lat >= settings.min_lat && node.lat <= settings.max_lat && node.lon >= settings.min_lon &&
           node.lon <= settings.max_lon;
}

// Returns true if `tags` has one of the tags of `wanted`, each written "key=value".
bool has_tag(const Tags& tags, const std::vector<std::string>& wanted) {
    for (const std::string& tag : wanted) {
        const std::size_t equal = tag.find('=');
        auto it = tags.find(tag.substr(0, equal));
        if (it != tags.end() && it->second == tag.substr(equal + 1)) return true;
    }
    return false;
}

// Returns the tags whose key is in `keys`, or every tag if `keys` is {"*"}.
Tags select_tags(const Tags& tags, const std::vector<std::string>& keys) {
    if (keys.size() == 1 && keys[0] == "*") return tags;
    Tags selected;
    for (const std::string& key : keys) {
        auto it = tags.find(key);
        if (it != tags.end()) selected.insert(*it);
    }
    return selected;
}

// Returns true if the edge source -> edge.target is kept: both nodes in the area, its way has one of the "edges" tags.
bool keep_edge(const Graph& graph, const Node& source, const Edge& edge, const PhysicalEnvironmentSettings& settings) {
    const OsmWay* way = graph.way_of(edge.id);
    return way != nullptr && in_area(source, settings) && in_area(*edge.target, settings) &&
           has_tag(way->osm.tags, settings.edges);
}

// Returns true if the node is kept for its own tags: in the area, with one of the "nodes" tags.
bool keep_node(const Node& node, const PhysicalEnvironmentSettings& settings) {
    return in_area(node, settings) && has_tag(node.osm.tags, settings.nodes);
}

// Adds the node to the environment with the fields the settings ask for; does nothing if it is already there.
void copy_node(const Node& node, const PhysicalEnvironmentSettings& settings, PhysicalEnvironment& environment) {
    if (environment.node(node.id) != nullptr) return;
    const bool position = settings.node_position;
    PhysicalEnvironment::Node& copy =
        environment.add_node(node.id, position ? node.lat : 0.0, position ? node.lon : 0.0);
    if (settings.node_osm_id) copy.osm_id = node.osm.osm_id;
    copy.tags = select_tags(node.osm.tags, settings.node_tags);
    if (settings.node_relations) copy.relations = node.osm.relations;
}

// Adds the edge source -> edge.target and its two nodes to the environment, with the fields the settings ask for.
void copy_edge(const Graph& graph, const Node& source, const Edge& edge, const PhysicalEnvironmentSettings& settings,
               PhysicalEnvironment& environment) {
    copy_node(source, settings, environment);
    copy_node(*edge.target, settings, environment);
    PhysicalEnvironment::Edge& copy = environment.add_edge(edge.id, source.id, edge.target->id);
    if (settings.edge_length) copy.length_m = edge.length_m;
    if (settings.edge_osm_id) copy.osm_way_id = edge.osm_way_id;
    const OsmWay* way = graph.way_of(edge.id);
    if (way == nullptr) return;
    copy.tags = select_tags(way->osm.tags, settings.edge_tags);
    if (settings.edge_relations) copy.relations = way->osm.relations;
}

// Keeps the settings used by translate.
PhysicalEnvironmentTranslator::PhysicalEnvironmentTranslator(PhysicalEnvironmentSettings settings)
    : settings_(std::move(settings)) {}

// Returns the physical environment built from `graph` (which is not changed).
PhysicalEnvironment PhysicalEnvironmentTranslator::translate(const Graph& graph) const {
    PhysicalEnvironment environment;
    for (const auto& [id, node] : graph.nodes()) {
        for (const Edge* edge : node.out_edges)
            if (keep_edge(graph, node, *edge, settings_)) copy_edge(graph, node, *edge, settings_, environment);
    }
    for (const auto& [id, node] : graph.nodes())
        if (keep_node(node, settings_)) copy_node(node, settings_, environment);
    return environment;
}

}  // namespace geospatial
