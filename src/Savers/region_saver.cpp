#include "Savers/region_saver.hpp"

#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "progress.hpp"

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

// What goes into one tile file.
struct Tile {
    std::vector<const Node*> nodes;
    std::map<std::int64_t, const Node*> linked_nodes;
    std::vector<std::pair<const Node*, const Edge*>> edges;  // source, edge
    std::vector<const OsmWay*> ways;
    std::vector<const OsmRelation*> relations;
};

static nlohmann::json tile_json(const Tile& tile) {
    nlohmann::json json{{"nodes", nlohmann::json::array()}, {"linked_nodes", nlohmann::json::array()},
                        {"edges", nlohmann::json::array()}, {"ways", nlohmann::json::array()},
                        {"relations", nlohmann::json::array()}};
    for (const Node* node : tile.nodes) json["nodes"].push_back(node_json(*node));
    for (const auto& [osm_id, node] : tile.linked_nodes) json["linked_nodes"].push_back(node_json(*node));
    for (const auto& [source, edge] : tile.edges)
        json["edges"].push_back(nlohmann::json{{"source", source->osm.osm_id}, {"target", edge->target->osm.osm_id},
                                               {"length_m", edge->length_m}, {"way", edge->osm_way_id}});
    for (const OsmWay* way : tile.ways) {
        json["ways"].push_back(osm_json(way->osm));
        json["ways"].back()["node_refs"] = way->node_refs;
    }
    for (const OsmRelation* relation : tile.relations) {
        nlohmann::json members = nlohmann::json::array();
        for (const OsmMember& member : relation->members)
            members.push_back(nlohmann::json{{"type", std::string(1, member.type)}, {"ref", member.ref}, {"role", member.role}});
        json["relations"].push_back(osm_json(relation->osm));
        json["relations"].back()["members"] = members;
    }
    return json;
}

// Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
RegionSaver::RegionSaver(const std::filesystem::path& folder, const GeospatialRegionSettings& settings)
    : folder_(folder), settings_(settings) {}

bool RegionSaver::in_box(const Node& node) const {
    return node.lat >= settings_.min_lat && node.lat <= settings_.max_lat && node.lon >= settings_.min_lon &&
           node.lon <= settings_.max_lon;
}

// Returns the file of the tile holding the point (lat, lon).
std::filesystem::path RegionSaver::tile_file(double lat, double lon) const {
    std::ostringstream grid;
    grid << settings_.tile_lat_minutes << "x" << settings_.tile_lon_minutes;
    const auto row = static_cast<std::int64_t>(std::floor(lat * 60 / settings_.tile_lat_minutes));
    const auto col = static_cast<std::int64_t>(std::floor(lon * 60 / settings_.tile_lon_minutes));
    return folder_ / grid.str() / (std::to_string(row) + "_" + std::to_string(col) + ".json.gz");
}

// Writes `graph` into the tiles of its nodes inside the box (a tile already there is replaced);
// returns false if a node has no OSM id or a file cannot be written.
bool RegionSaver::save(const Graph& graph) const {
    std::map<std::filesystem::path, Tile> tiles;
    std::unordered_map<std::int64_t, Tile*> node_tiles;  // OSM id of a node inside the box -> its tile

    // Nodes inside the box go into the tile of their position.
    for (const auto& [id, node] : graph.nodes()) {
        if (node.osm.osm_id == 0) return false;
        if (!in_box(node)) continue;
        Tile& tile = tiles[tile_file(node.lat, node.lon)];
        tile.nodes.push_back(&node);
        node_tiles[node.osm.osm_id] = &tile;
    }

    // An edge goes into the tiles of its nodes inside the box; each of these tiles also gets a copy of the other node
    // in "linked_nodes", so a tile alone keeps every connection of its nodes.
    for (const auto& [id, node] : graph.nodes())
        for (const Edge* edge : node.out_edges) {
            const auto source = node_tiles.find(node.osm.osm_id);
            const auto target = node_tiles.find(edge->target->osm.osm_id);
            Tile* source_tile = source == node_tiles.end() ? nullptr : source->second;
            Tile* target_tile = target == node_tiles.end() ? nullptr : target->second;
            if (source_tile != nullptr) source_tile->edges.push_back({&node, edge});
            if (source_tile == target_tile) continue;
            if (target_tile != nullptr) target_tile->edges.push_back({&node, edge});
            if (source_tile != nullptr) source_tile->linked_nodes[edge->target->osm.osm_id] = edge->target;
            if (target_tile != nullptr) target_tile->linked_nodes[node.osm.osm_id] = &node;
        }

    // Ways go into every tile holding one of their nodes.
    std::unordered_map<std::int64_t, std::set<Tile*>> way_tiles;
    for (const auto& [id, way] : graph.ways) {
        for (std::int64_t ref : way.node_refs)
            if (node_tiles.contains(ref)) way_tiles[id].insert(node_tiles.at(ref));
        for (Tile* tile : way_tiles[id]) tile->ways.push_back(&way);
    }

    // Relations go into every tile holding one of their members; a relation member brings its own
    // tiles, so this is repeated until nothing changes.
    std::unordered_map<std::int64_t, std::set<Tile*>> relation_tiles;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& [id, relation] : graph.relations)
            for (const OsmMember& member : relation.members) {
                std::set<Tile*> member_tiles;
                if (member.type == 'n' && node_tiles.contains(member.ref)) member_tiles.insert(node_tiles.at(member.ref));
                if (member.type == 'w' && way_tiles.contains(member.ref)) member_tiles = way_tiles.at(member.ref);
                if (member.type == 'r' && relation_tiles.contains(member.ref)) member_tiles = relation_tiles.at(member.ref);
                for (Tile* tile : member_tiles)
                    if (relation_tiles[id].insert(tile).second) changed = true;
            }
    }
    for (const auto& [id, relation] : graph.relations)
        for (Tile* tile : relation_tiles[id]) tile->relations.push_back(&relation);

    // One JSON in memory at a time.
    Progress bar("Save tiles", tiles.size());
    for (const auto& [file, tile] : tiles) {
        if (!write_json(file, tile_json(tile))) return false;
        bar.next();
    }
    return true;
}

}  // namespace geospatial
