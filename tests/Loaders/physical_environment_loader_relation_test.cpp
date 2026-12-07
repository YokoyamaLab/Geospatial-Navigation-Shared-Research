// Relation test of RegionSaver::save() and PhysicalEnvironmentLoader::load(): the area is taken back from the
// saved tiles, whole across a tile border.

#include "Loaders/physical_environment_loader.hpp"
#include "Savers/region_saver.hpp"
#include "Savers/region_test_graph.hpp"
#include "test_support.hpp"

#include <set>

using namespace geospatial;

// Returns the OSM ids of the nodes of `environment`.
static std::set<std::int64_t> osm_ids(const PhysicalEnvironment& environment) {
    std::set<std::int64_t> ids;
    for (const auto& [id, node] : environment.nodes()) ids.insert(node.osm_id);
    return ids;
}

// save() then load(): an area across the border of tiles 53_139 and 53_140 keeps the edges crossing it; an
// area inside tile 53_139 drops the linked nodes outside it.
static void test_save_then_load() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "physical_environment_loader_relation_test";
    std::filesystem::remove_all(folder);
    CHECK(RegionSaver(folder, region_test_settings()).save(region_test_graph()));
    const PhysicalEnvironmentLoader loader(folder, region_test_settings());

    const PhysicalEnvironment across = loader.load(35.685, 139.765, 35.71, 140.2);  // nodes 102 and 103
    CHECK(osm_ids(across) == (std::set<std::int64_t>{102, 103}));
    CHECK(across.edges().size() == 2);  // 102->103 and 103->102
    for (const auto& [id, edge] : across.edges()) CHECK(edge.length_m == 30000.0 && edge.tags.at("highway") == "primary");

    const PhysicalEnvironment tokyo = loader.load(35.6, 139.7, 35.75, 139.8);  // nodes 101 and 102
    CHECK(osm_ids(tokyo) == (std::set<std::int64_t>{101, 102}));
    CHECK(tokyo.edges().size() == 2);  // 101<->102; the edges to the linked nodes 103 and 104 leave the area
}

int main() {
    RUN(test_save_then_load);
    return test_report();
}
