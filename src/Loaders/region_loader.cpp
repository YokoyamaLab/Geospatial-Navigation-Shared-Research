#include "Loaders/region_loader.hpp"

#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

#include "progress.hpp"
#include "project_path.hpp"

namespace geospatial {

// Returns the OSM data of one element read from its JSON.
static OsmData osm_from_json(const nlohmann::json& json) {
    OsmData osm;
    osm.osm_id = json.at("osm_id").get<std::int64_t>();
    osm.tags = json.at("tags").get<std::map<std::string, std::string>>();
    const nlohmann::json& meta = json.at("meta");
    osm.meta.version = meta.at("version").get<std::uint32_t>();
    osm.meta.changeset = meta.at("changeset").get<std::int64_t>();
    osm.meta.timestamp = meta.at("timestamp").get<std::int64_t>();
    osm.meta.uid = meta.at("uid").get<std::int64_t>();
    osm.meta.user = meta.at("user").get<std::string>();
    osm.meta.visible = meta.at("visible").get<bool>();
    for (const nlohmann::json& membership : json.at("relations"))
        osm.relations.push_back(OsmMembership{membership.at("relation_id").get<std::int64_t>(),
                                              membership.at("role").get<std::string>()});
    return osm;
}

// Keeps the region folder (data/regions; another folder for the tests) and the settings of its tiles.
RegionLoader::RegionLoader(const std::filesystem::path& folder, const GeospatialRegionSettings& settings)
    : folder_(folder), settings_(settings) {}

// Returns the file of the tile at (row, col): <folder>/<lat minutes>x<lon minutes>/<row>_<col>.json.gz
std::filesystem::path RegionLoader::tile_file(std::int64_t row, std::int64_t col) const {
    std::ostringstream grid;
    grid << settings_.tile_lat_minutes << "x" << settings_.tile_lon_minutes;
    return folder_ / grid.str() / (std::to_string(row) + "_" + std::to_string(col) + ".json.gz");
}

// Returns the graph of every tile touched by the box (degrees) and of their linked nodes; a tile with no
// file holds no data, and an edge is kept only if its two nodes are loaded. Throws if a tile file cannot be read.
Graph RegionLoader::load(double min_lat, double min_lon, double max_lat, double max_lon) const {
    // Rows and columns of the tiles touched by the box: row = floor(lat * 60 / lat minutes), same for col.
    const auto first_row = static_cast<std::int64_t>(std::floor(min_lat * 60 / settings_.tile_lat_minutes));
    const auto last_row = static_cast<std::int64_t>(std::floor(max_lat * 60 / settings_.tile_lat_minutes));
    const auto first_col = static_cast<std::int64_t>(std::floor(min_lon * 60 / settings_.tile_lon_minutes));
    const auto last_col = static_cast<std::int64_t>(std::floor(max_lon * 60 / settings_.tile_lon_minutes));
    std::vector<nlohmann::json> tiles;
    Progress bar("Load tiles", static_cast<std::size_t>((last_row - first_row + 1) * (last_col - first_col + 1)));
    for (std::int64_t row = first_row; row <= last_row; ++row)
        for (std::int64_t col = first_col; col <= last_col; ++col) {
            const std::filesystem::path file = tile_file(row, col);
            if (std::filesystem::exists(inside_project(file))) tiles.push_back(read_json(file));
            bar.next();
        }

    Graph graph;

    // Nodes first, each once: the nodes of the tiles, then the linked nodes (copies of nodes of other tiles)
    // whose own tile is not loaded.
    std::unordered_map<std::int64_t, GeoId> ids;  // OSM node id -> id in the graph
    for (const char* list : {"nodes", "linked_nodes"})
        for (const nlohmann::json& tile : tiles)
            for (const nlohmann::json& node : tile.at(list)) {
                const std::int64_t osm_id = node.at("osm_id").get<std::int64_t>();
                if (ids.contains(osm_id)) continue;
                ids[osm_id] = graph.add_node(node.at("lat").get<double>(), node.at("lon").get<double>(), osm_from_json(node));
            }

    // Ways and relations: a copy is in each tile that needs it; the first one read is kept.
    for (const nlohmann::json& tile : tiles) {
        for (const nlohmann::json& json : tile.at("ways")) {
            OsmWay way;
            way.osm = osm_from_json(json);
            way.node_refs = json.at("node_refs").get<std::vector<std::int64_t>>();
            graph.ways.try_emplace(way.osm.osm_id, way);
        }
        for (const nlohmann::json& json : tile.at("relations")) {
            OsmRelation relation;
            relation.osm = osm_from_json(json);
            for (const nlohmann::json& member : json.at("members"))
                relation.members.push_back(OsmMember{member.at("type").get<std::string>()[0],
                                                     member.at("ref").get<std::int64_t>(),
                                                     member.at("role").get<std::string>()});
            graph.relations.try_emplace(relation.osm.osm_id, relation);
        }
    }

    // Edges whose two nodes are loaded, each once (an edge crossing two tiles is in both); each one is also
    // listed in its way.
    std::set<std::tuple<std::int64_t, std::int64_t, std::int64_t>> loaded;  // (source, target, way) already added
    for (const nlohmann::json& tile : tiles)
        for (const nlohmann::json& edge : tile.at("edges")) {
            const auto source = ids.find(edge.at("source").get<std::int64_t>());
            const auto target = ids.find(edge.at("target").get<std::int64_t>());
            if (source == ids.end() || target == ids.end()) continue;
            const std::int64_t way_id = edge.at("way").get<std::int64_t>();
            if (!loaded.insert({source->first, target->first, way_id}).second) continue;
            const GeoId id = graph.add_edge(source->second, target->second, edge.at("length_m").get<double>(), way_id);
            const auto way = graph.ways.find(way_id);
            if (way != graph.ways.end()) way->second.edges.push_back(id);
        }

    return graph;
}

}  // namespace geospatial
