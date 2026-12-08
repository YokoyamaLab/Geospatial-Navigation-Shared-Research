#include "GIS/environment_selector.hpp"

#include <utility>

#include "progress.hpp"

namespace geospatial {

// Keeps the settings used by translate.
EnvironmentSelector::EnvironmentSelector(PhysicalEnvironmentSettings settings) : settings_(std::move(settings)) {}

// Returns a new physical environment holding only what the settings ask for.
PhysicalEnvironment EnvironmentSelector::translate(PhysicalEnvironment environment) const {
    const std::set<GeoId> kept = largest_component(environment);
    PhysicalEnvironment selected;
    Progress bar("Select edges and nodes", environment.nodes().size());
    // Edges whose tags have one of "edges", with their two nodes (an edge does not store its source:
    // it is the node whose out_edges hold it). Its target is in the same component as its source.
    for (const auto& [id, node] : environment.nodes()) {
        bar.next();
        for (const PhysicalEnvironment::Edge* edge : node.out_edges)
            if (kept.contains(id) && has_tag(edge->tags, settings_.edges)) {
                copy_node(node, selected);
                copy_node(*edge->target, selected);
                copy_edge(node.id, *edge, selected);
            }
    }
    // Nodes whose tags have one of "nodes".
    for (const auto& [id, node] : environment.nodes())
        if (kept.contains(id) && has_tag(node.tags, settings_.nodes)) copy_node(node, selected);
    return selected;
}

// Returns true if `tags` holds one of the tags of `wanted`, each written "key=value".
bool EnvironmentSelector::has_tag(const std::map<std::string, std::string>& tags, const std::vector<std::string>& wanted) {
    for (const std::string& tag : wanted) {
        const std::size_t equal = tag.find('=');
        const auto it = tags.find(tag.substr(0, equal));
        if (it != tags.end() && it->second == tag.substr(equal + 1)) return true;
    }
    return false;
}

// Returns the ids of the nodes of the largest connected component (directions ignored) made of the edges
// whose tags have one of "edges" and of the nodes whose tags have one of "nodes"; on a tie, the component
// holding the smallest id.
std::set<GeoId> EnvironmentSelector::largest_component(const PhysicalEnvironment& environment) const {
    std::map<GeoId, std::vector<GeoId>> neighbours;  // selected node -> nodes linked by a selected edge
    for (const auto& [id, node] : environment.nodes()) {
        if (has_tag(node.tags, settings_.nodes)) neighbours[id];
        for (const PhysicalEnvironment::Edge* edge : node.out_edges)
            if (has_tag(edge->tags, settings_.edges)) {
                neighbours[id].push_back(edge->target->id);
                neighbours[edge->target->id].push_back(id);
            }
    }

    std::set<GeoId> largest;
    std::set<GeoId> seen;
    for (const auto& [start, unused] : neighbours) {
        if (!seen.insert(start).second) continue;  // already in a component
        std::set<GeoId> component{start};
        std::vector<GeoId> to_visit{start};
        while (!to_visit.empty()) {
            const GeoId id = to_visit.back();
            to_visit.pop_back();
            for (const GeoId next : neighbours.at(id))
                if (seen.insert(next).second) {
                    component.insert(next);
                    to_visit.push_back(next);
                }
        }
        if (component.size() > largest.size()) largest = std::move(component);
    }
    return largest;
}

// Returns the tags whose key is in `keys`, or every tag if `keys` is {"*"}.
std::map<std::string, std::string> EnvironmentSelector::select_tags(const std::map<std::string, std::string>& tags,
                                                                    const std::vector<std::string>& keys) {
    if (keys.size() == 1 && keys[0] == "*") return tags;
    std::map<std::string, std::string> selected;
    for (const std::string& key : keys) {
        const auto it = tags.find(key);
        if (it != tags.end()) selected.insert(*it);
    }
    return selected;
}

// Adds `node` to `selected` with the fields asked for; does nothing if it is already there.
void EnvironmentSelector::copy_node(const PhysicalEnvironment::Node& node, PhysicalEnvironment& selected) const {
    if (selected.node(node.id) != nullptr) return;
    PhysicalEnvironment::Node& copy = selected.add_node(node.id, settings_.node_position ? node.lat : 0.0,
                                                        settings_.node_position ? node.lon : 0.0);
    if (settings_.node_osm_id) copy.osm_id = node.osm_id;
    copy.tags = select_tags(node.tags, settings_.node_tags);
    if (settings_.node_relations) copy.relations = node.relations;
}

// Adds the edge source -> edge.target to `selected` with the fields asked for (its two nodes must be there).
void EnvironmentSelector::copy_edge(GeoId source, const PhysicalEnvironment::Edge& edge,
                                    PhysicalEnvironment& selected) const {
    PhysicalEnvironment::Edge& copy = selected.add_edge(edge.id, source, edge.target->id);
    if (settings_.edge_length) copy.length_m = edge.length_m;
    if (settings_.edge_osm_id) copy.osm_way_id = edge.osm_way_id;
    copy.tags = select_tags(edge.tags, settings_.edge_tags);
    if (settings_.edge_relations) copy.relations = edge.relations;
}

}  // namespace geospatial
