#include "Savers/physical_environment_saver.hpp"

#include <vector>

#include "progress.hpp"

namespace geospatial {

// Returns the OSM relations of one element as JSON: [{"relation_id": ..., "role": ...}].
static nlohmann::json relations_json(const std::vector<OsmMembership>& relations) {
    nlohmann::json json = nlohmann::json::array();
    for (const OsmMembership& membership : relations)
        json.push_back(nlohmann::json{{"relation_id", membership.relation_id}, {"role", membership.role}});
    return json;
}

// Keeps the area folder (data/area; another folder for the tests) and the settings naming the file.
PhysicalEnvironmentSaver::PhysicalEnvironmentSaver(const std::filesystem::path& folder,
                                                   const PhysicalEnvironmentSettings& settings)
    : folder_(folder), settings_(settings) {}

// Returns the file written by save: <folder>/<experiment>_<region>.json.
std::filesystem::path PhysicalEnvironmentSaver::file() const {
    return folder_ / (settings_.experiment + "_" + settings_.region + ".json");
}

// Writes `environment` into file() (a file already there is replaced); returns false if it cannot be written.
bool PhysicalEnvironmentSaver::save(const PhysicalEnvironment& environment) const {
    // nlohmann::json writes the keys in alphabetical order: "area" (the header) comes first.
    nlohmann::json json{{"area", {{"experiment", settings_.experiment}, {"region", settings_.region},
                                  {"min_lat", settings_.min_lat}, {"min_lon", settings_.min_lon},
                                  {"max_lat", settings_.max_lat}, {"max_lon", settings_.max_lon}}},
                        {"nodes", nlohmann::json::array()},
                        {"edges", nlohmann::json::array()}};
    Progress bar("Save physical environment", environment.nodes().size());
    for (const auto& [id, node] : environment.nodes()) {
        bar.next();
        json["nodes"].push_back(nlohmann::json{{"id", id}, {"lat", node.lat}, {"lon", node.lon},
                                               {"osm_id", node.osm_id}, {"tags", node.tags},
                                               {"relations", relations_json(node.relations)}});
        // An edge does not store its source: it is the node whose out_edges hold it.
        for (const PhysicalEnvironment::Edge* edge : node.out_edges)
            json["edges"].push_back(nlohmann::json{{"id", edge->id}, {"source", id}, {"target", edge->target->id},
                                                   {"length_m", edge->length_m}, {"osm_way_id", edge->osm_way_id},
                                                   {"tags", edge->tags},
                                                   {"relations", relations_json(edge->relations)}});
    }
    return write_json(file(), json);
}

}  // namespace geospatial
