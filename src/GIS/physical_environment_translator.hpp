#ifndef GIS_PHYSICAL_ENVIRONMENT_TRANSLATOR_HPP
#define GIS_PHYSICAL_ENVIRONMENT_TRANSLATOR_HPP

#include <map>
#include <string>
#include <vector>

#include "Readers/physical_environment_reader.hpp"
#include "Structures/graph.hpp"
#include "Structures/physical_environment.hpp"

// Details: explainations/GIS/physical_environment_translator.md

namespace geospatial {

using Tags = std::map<std::string, std::string>;

// Returns true if the node is inside the area of the settings (bounds included).
bool in_area(const Node& node, const PhysicalEnvironmentSettings& settings);

// Returns true if `tags` has one of the tags of `wanted`, each written "key=value".
bool has_tag(const Tags& tags, const std::vector<std::string>& wanted);

// Returns the tags whose key is in `keys`, or every tag if `keys` is {"*"}.
Tags select_tags(const Tags& tags, const std::vector<std::string>& keys);

// Returns true if the edge source -> edge.target is kept: both nodes in the area, its way has one of the "edges" tags.
bool keep_edge(const Graph& graph, const Node& source, const Edge& edge, const PhysicalEnvironmentSettings& settings);

// Returns true if the node is kept for its own tags: in the area, with one of the "nodes" tags.
bool keep_node(const Node& node, const PhysicalEnvironmentSettings& settings);

// Adds the node to the environment with the fields the settings ask for; does nothing if it is already there.
void copy_node(const Node& node, const PhysicalEnvironmentSettings& settings, PhysicalEnvironment& environment);

// Adds the edge source -> edge.target and its two nodes to the environment, with the fields the settings ask for.
void copy_edge(const Graph& graph, const Node& source, const Edge& edge, const PhysicalEnvironmentSettings& settings,
               PhysicalEnvironment& environment);

// Builds the physical environment of an experiment from the area's Graph, keeping what the settings ask for.
// Use: PhysicalEnvironment env = PhysicalEnvironmentTranslator(settings).translate(graph);
class PhysicalEnvironmentTranslator {
public:
    // Keeps the settings used by translate.
    explicit PhysicalEnvironmentTranslator(PhysicalEnvironmentSettings settings);

    // Returns the physical environment built from `graph` (which is not changed).
    PhysicalEnvironment translate(const Graph& graph) const;

private:
    PhysicalEnvironmentSettings settings_;
};

}  // namespace geospatial

#endif  // GIS_PHYSICAL_ENVIRONMENT_TRANSLATOR_HPP
