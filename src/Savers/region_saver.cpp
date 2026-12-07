#include "Savers/region_saver.hpp"

#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>

namespace geospatial {

// Returns the OSM data of one element as JSON.
static nlohmann::json osm_json(const OsmData& osm) {
    nlohmann::json relations = nlohmann::json::array();
    for (const OsmMembership& membership : osm.relations)
        relations.push_back(nlohmann::json{{"relation_id", membership.relation_id}, {"role", membership.role}});
    const nlohmann::json meta{{"version", osm.meta.version}, {"changeset", osm.meta.changeset},
                              {"timestamp", osm.meta.timestamp}, {"uid", osm.meta.uid},
                              {"user", osm.meta.user}, {"visible", osm.meta.visible}};
    return nlohmann::json{{"osm_id", osm.osm_id}, {"tags", osm.tags}, {"meta", meta}, {"relations", relations}};
}

// Returns the JSON of one node: its OSM data and its position.
static nlohmann::json node_json(const Node& node) {
    nlohmann::json json = osm_json(node.osm);
    json["lat"] = node.lat;
    json["lon"] = node.lon;
    return json;
}

// Returns the JSON of the tile `file` in `files`, created with its five empty lists if needed.
static nlohmann::json& file_of(std::map<std::filesystem::path, nlohmann::json>& files, const std::filesystem::path& file) {
    auto [it, added] = files.try_emplace(file);
    if (added)
        it->second = nlohmann::json{{"nodes", nlohmann::json::array()}, {"linked_nodes", nlohmann::json::array()},
                                    {"edges", nlohmann::json::array()}, {"ways", nlohmann::json::array()},
                                    {"relations", nlohmann::json::array()}};
    return it->second;
}

// Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
RegionSaver::RegionSaver(const std::filesystem::path& folder, const GeospatialRegionSettings& settings)
    : folder_(folder), settings_(settings) {}

// Returns the file of the tile holding the point (lat, lon).
std::filesystem::path RegionSaver::tile_file(double lat, double lon) const {
    std::ostringstream grid;
    grid << settings_.tile_lat_minutes << "x" << settings_.tile_lon_minutes;
    const auto row = static_cast<std::int64_t>(std::floor(lat * 60 / settings_.tile_lat_minutes));
    const auto col = static_cast<std::int64_t>(std::floor(lon * 60 / settings_.tile_lon_minutes));
    return folder_ / grid.str() / (std::to_string(row) + "_" + std::to_string(col) + ".json");
}

// Writes `graph` into the tiles it covers (a tile already there is replaced);
// returns false if a node has no OSM id or a file cannot be written.
bool RegionSaver::save(const Graph& graph) const {
    std::map<std::filesystem::path, nlohmann::json> files;               // one JSON per tile file
    std::unordered_map<std::int64_t, std::filesystem::path> node_tiles;  // OSM node id -> its tile file

    // Nodes go into the tile of their position.
    for (const auto& [id, node] : graph.nodes()) {
        if (node.osm.osm_id == 0) return false;
        node_tiles[node.osm.osm_id] = tile_file(node.lat, node.lon);
        file_of(files, node_tiles.at(node.osm.osm_id))["nodes"].push_back(node_json(node));
    }

    // An edge goes into the tiles of its two nodes; each of these tiles also gets a copy of the other node in
    // "linked_nodes", so a tile alone keeps every connection of its nodes.
    std::set<std::pair<std::filesystem::path, std::int64_t>> linked;  // (tile, OSM node id) already copied
    for (const auto& [id, node] : graph.nodes())
        for (const Edge* edge : node.out_edges) {
            const Node& target = *edge->target;
            const std::filesystem::path& source_tile = node_tiles.at(node.osm.osm_id);
            const std::filesystem::path& target_tile = node_tiles.at(target.osm.osm_id);
            const nlohmann::json json{{"source", node.osm.osm_id}, {"target", target.osm.osm_id},
                                      {"length_m", edge->length_m}, {"way", edge->osm_way_id}};
            file_of(files, source_tile)["edges"].push_back(json);
            if (target_tile == source_tile) continue;
            file_of(files, target_tile)["edges"].push_back(json);
            if (linked.insert({source_tile, target.osm.osm_id}).second)
                file_of(files, source_tile)["linked_nodes"].push_back(node_json(target));
            if (linked.insert({target_tile, node.osm.osm_id}).second)
                file_of(files, target_tile)["linked_nodes"].push_back(node_json(node));
        }

    // Ways go into every tile holding one of their nodes.
    std::map<std::int64_t, std::set<std::filesystem::path>> way_tiles;
    for (const auto& [id, way] : graph.ways) {
        for (std::int64_t ref : way.node_refs)
            if (node_tiles.contains(ref)) way_tiles[id].insert(node_tiles.at(ref));
        nlohmann::json json = osm_json(way.osm);
        json["node_refs"] = way.node_refs;
        for (const std::filesystem::path& tile : way_tiles[id]) file_of(files, tile)["ways"].push_back(json);
    }

    // Relations go into every tile holding one of their members; a relation member brings its own
    // tiles, so this is repeated until nothing changes.
    std::map<std::int64_t, std::set<std::filesystem::path>> relation_tiles;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& [id, relation] : graph.relations)
            for (const OsmMember& member : relation.members) {
                std::set<std::filesystem::path> member_tiles;
                if (member.type == 'n' && node_tiles.contains(member.ref)) member_tiles.insert(node_tiles.at(member.ref));
                if (member.type == 'w' && way_tiles.contains(member.ref)) member_tiles = way_tiles.at(member.ref);
                if (member.type == 'r' && relation_tiles.contains(member.ref)) member_tiles = relation_tiles.at(member.ref);
                for (const std::filesystem::path& tile : member_tiles)
                    if (relation_tiles[id].insert(tile).second) changed = true;
            }
    }
    for (const auto& [id, relation] : graph.relations) {
        nlohmann::json json = osm_json(relation.osm);
        json["members"] = nlohmann::json::array();
        for (const OsmMember& member : relation.members)
            json["members"].push_back(nlohmann::json{{"type", std::string(1, member.type)},
                                                     {"ref", member.ref},
                                                     {"role", member.role}});
        for (const std::filesystem::path& tile : relation_tiles[id]) file_of(files, tile)["relations"].push_back(json);
    }

    // One file per tile.
    for (const auto& [file, json] : files)
        if (!write_json(file, json)) return false;
    return true;
}

}  // namespace geospatial
