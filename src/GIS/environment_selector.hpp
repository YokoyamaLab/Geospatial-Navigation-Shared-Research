#ifndef GIS_ENVIRONMENT_SELECTOR_HPP
#define GIS_ENVIRONMENT_SELECTOR_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "GIS/generic_translator.hpp"
#include "Readers/physical_environment_reader.hpp"
#include "Structures/physical_environment.hpp"

// Details: explainations/GIS/environment_selector.md

namespace geospatial {

// Translator of the physical environment: keeps only what the settings of the physical environment reader
// ask for. In: a physical environment (the area, every field filled). Out: a new physical environment with
// the edges whose tags have one of "edges", their two nodes, the nodes whose tags have one of "nodes",
// then only the largest connected component of all these (directions ignored), with only the fields asked
// for. Ids stay the same.
// Use: environment = EnvironmentSelector(PhysicalEnvironmentReader(file).read()).translate(std::move(environment));
class EnvironmentSelector : public GenericTranslator<PhysicalEnvironment> {
public:
    // Keeps the settings used by translate.
    explicit EnvironmentSelector(PhysicalEnvironmentSettings settings);

    // Returns a new physical environment holding only what the settings ask for.
    PhysicalEnvironment translate(PhysicalEnvironment environment) const override;

private:
    // Returns true if `tags` holds one of the tags of `wanted`, each written "key=value".
    static bool has_tag(const std::map<std::string, std::string>& tags, const std::vector<std::string>& wanted);

    // Returns the ids of the nodes of the largest connected component (directions ignored) made of the edges
    // whose tags have one of "edges" and of the nodes whose tags have one of "nodes"; on a tie, the component
    // holding the smallest id.
    std::set<GeoId> largest_component(const PhysicalEnvironment& environment) const;

    // Returns the tags whose key is in `keys`, or every tag if `keys` is {"*"}.
    static std::map<std::string, std::string> select_tags(const std::map<std::string, std::string>& tags,
                                                          const std::vector<std::string>& keys);

    // Adds `node` to `selected` with the fields asked for; does nothing if it is already there.
    void copy_node(const PhysicalEnvironment::Node& node, PhysicalEnvironment& selected) const;

    // Adds the edge source -> edge.target to `selected` with the fields asked for (its two nodes must be there).
    void copy_edge(GeoId source, const PhysicalEnvironment::Edge& edge, PhysicalEnvironment& selected) const;

    PhysicalEnvironmentSettings settings_;
};

}  // namespace geospatial

#endif  // GIS_ENVIRONMENT_SELECTOR_HPP
