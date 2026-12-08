// Relation test of RegionSaver::save() and RegionLoader::load(): what is saved is loaded back.

#include "Loaders/region_loader.hpp"
#include "Savers/region_saver.hpp"
#include "Savers/region_test_graph.hpp"
#include "test_support.hpp"

#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

using namespace geospatial;

// Returns true if two elements carry the same OSM data.
static bool same_osm(const OsmData& a, const OsmData& b) {
    if (a.relations.size() != b.relations.size()) return false;
    for (std::size_t i = 0; i < a.relations.size(); ++i)
        if (a.relations[i].relation_id != b.relations[i].relation_id || a.relations[i].role != b.relations[i].role) return false;
    return a.osm_id == b.osm_id && a.tags == b.tags && a.meta.version == b.meta.version &&
           a.meta.changeset == b.meta.changeset && a.meta.timestamp == b.meta.timestamp && a.meta.uid == b.meta.uid &&
           a.meta.user == b.meta.user && a.meta.visible == b.meta.visible;
}

// Returns the edges of `graph` as (source OSM id, target OSM id, length, way), whatever the graph ids.
static std::multiset<std::tuple<std::int64_t, std::int64_t, double, std::int64_t>> edges_of(const Graph& graph) {
    std::multiset<std::tuple<std::int64_t, std::int64_t, double, std::int64_t>> edges;
    for (const auto& [id, node] : graph.nodes())
        for (const Edge* edge : node.out_edges)
            edges.insert({node.osm.osm_id, edge->target->osm.osm_id, edge->length_m, edge->osm_way_id});
    return edges;
}

// Returns the nodes of `graph` by OSM id.
static std::map<std::int64_t, const Node*> nodes_of(const Graph& graph) {
    std::map<std::int64_t, const Node*> nodes;
    for (const auto& [id, node] : graph.nodes()) nodes[node.osm.osm_id] = &node;
    return nodes;
}

// save() then load() of every tile: same nodes (position and OSM data), same edges (one has no way),
// same ways, same relations, except relation 9 whose only member is outside the graph.
static void test_save_then_load_all() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_relation_test";
    std::filesystem::remove_all(folder);
    const Graph saved = region_test_graph();
    CHECK(RegionSaver(folder, region_test_settings()).save(saved));
    const Graph loaded = RegionLoader(folder, region_test_settings()).load(-1.0, -1.0, 37.0, 141.0);

    const auto saved_nodes = nodes_of(saved);
    const auto loaded_nodes = nodes_of(loaded);
    CHECK(loaded_nodes.size() == saved_nodes.size());
    for (const auto& [osm_id, node] : saved_nodes) {
        CHECK(loaded_nodes.contains(osm_id));
        if (!loaded_nodes.contains(osm_id)) continue;
        const Node* twin = loaded_nodes.at(osm_id);
        CHECK(twin->lat == node->lat && twin->lon == node->lon && same_osm(twin->osm, node->osm));
    }

    CHECK(edges_of(loaded) == edges_of(saved));

    CHECK(loaded.ways.size() == saved.ways.size());
    for (const auto& [id, way] : saved.ways) {
        CHECK(loaded.ways.contains(id));
        if (!loaded.ways.contains(id)) continue;
        const OsmWay& twin = loaded.ways.at(id);
        CHECK(same_osm(twin.osm, way.osm) && twin.node_refs == way.node_refs && twin.edges.size() == way.edges.size());
    }

    CHECK(loaded.relations.size() == 3 && !loaded.relations.contains(9));
    for (std::int64_t id : {7, 8, 10}) {
        CHECK(loaded.relations.contains(id));
        if (!loaded.relations.contains(id)) continue;
        const OsmRelation& twin = loaded.relations.at(id);
        const OsmRelation& original = saved.relations.at(id);
        CHECK(same_osm(twin.osm, original.osm) && twin.members.size() == original.members.size());
        for (std::size_t i = 0; i < twin.members.size() && i < original.members.size(); ++i)
            CHECK(twin.members[i].type == original.members[i].type && twin.members[i].ref == original.members[i].ref &&
                  twin.members[i].role == original.members[i].role);
    }
}

// save() then load() of the tile of Tokyo only: its nodes, their linked nodes, every edge touching its nodes
// (none lost at the borders), and the ways and relations they need.
static void test_save_then_load_one_tile() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_relation_one_test";
    std::filesystem::remove_all(folder);
    CHECK(RegionSaver(folder, region_test_settings()).save(region_test_graph()));
    const Graph tokyo = RegionLoader(folder, region_test_settings()).load(35.60, 139.60, 35.80, 139.90);

    CHECK(nodes_of(tokyo).size() == 4);  // 101, 102, and the linked nodes 103 and 104
    for (std::int64_t osm_id : {101, 102, 103, 104}) CHECK(nodes_of(tokyo).contains(osm_id));
    CHECK(tokyo.edges().size() == 6);  // 101<->102, 102<->103, 102->104, 104->102
    CHECK(tokyo.ways.size() == 2 && tokyo.ways.at(900).edges.size() == 4 && tokyo.ways.at(901).edges.size() == 1);
    CHECK(tokyo.relations.size() == 2);
}

// save() then load() of a small box just south-west of (0, 0): the loader finds tile -1_-1 (rounded
// down, not toward 0) and its node 106.
static void test_save_then_load_south_west() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_relation_south_west_test";
    std::filesystem::remove_all(folder);
    CHECK(RegionSaver(folder, region_test_settings()).save(region_test_graph()));
    const Graph south_west = RegionLoader(folder, region_test_settings()).load(-0.2, -0.2, -0.05, -0.05);
    CHECK(nodes_of(south_west).size() == 1 && nodes_of(south_west).contains(106));
}

// save() then load() of a tile cut in the middle: throws instead of giving a part of the tile.
static void test_save_then_load_cut_tile() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "region_relation_cut_test";
    std::filesystem::remove_all(folder);
    CHECK(RegionSaver(folder, region_test_settings()).save(region_test_graph()));
    const std::filesystem::path tile = folder / "40x60" / "53_139.json.gz";
    std::filesystem::resize_file(tile, std::filesystem::file_size(tile) / 2);
    CHECK_THROWS(RegionLoader(folder, region_test_settings()).load(35.60, 139.60, 35.80, 139.90), std::runtime_error);
}

int main() {
    RUN(test_save_then_load_all);
    RUN(test_save_then_load_one_tile);
    RUN(test_save_then_load_south_west);
    RUN(test_save_then_load_cut_tile);
    return test_report();
}
