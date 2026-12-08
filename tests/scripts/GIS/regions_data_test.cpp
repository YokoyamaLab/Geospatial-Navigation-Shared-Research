// For each query of data/query/osmtograph whose OSM file is in data/OSM: every tile holding a node has its file in
// data/regions. Reads the whole OSM file: run it alone, after osm_to_graph, with "main tests data".

#include "Readers/geospatial_region_reader.hpp"
#include "project_path.hpp"
#include "test_support.hpp"

#include <osmium/io/any_input.hpp>
#include <osmium/osm/node.hpp>

#include <cmath>
#include <filesystem>
#include <set>
#include <sstream>
#include <string>
#include <utility>

using namespace geospatial;

using Tile = std::pair<std::int64_t, std::int64_t>;  // row, col

static std::set<Tile> expected_tiles(const std::filesystem::path& osm_file, const GeospatialRegionSettings& settings) {
    std::set<Tile> tiles;
    Tile last;
    osmium::io::Reader reader(inside_project(osm_file).string(), osmium::osm_entity_bits::node);
    while (const osmium::memory::Buffer buffer = reader.read())
        for (const osmium::Node& node : buffer.select<osmium::Node>()) {
            if (!node.location().valid()) continue;
            const double lat = node.location().lat();
            const double lon = node.location().lon();
            if (lat < settings.min_lat || lat > settings.max_lat || lon < settings.min_lon || lon > settings.max_lon) continue;
            const Tile tile{static_cast<std::int64_t>(std::floor(lat * 60 / settings.tile_lat_minutes)),
                            static_cast<std::int64_t>(std::floor(lon * 60 / settings.tile_lon_minutes))};
            if (!tiles.empty() && tile == last) continue;
            tiles.insert(tile);
            last = tile;
        }
    reader.close();
    return tiles;
}

static void test_every_tile_is_there() {
    const std::filesystem::path data = TEST_DATA_DIR;
    int checked = 0;
    for (const auto& query : std::filesystem::directory_iterator(data / "query" / "osmtograph")) {
        const GeospatialRegionSettings settings = GeospatialRegionReader(query.path()).read();
        const std::string name = query.path().filename().string();
        if (!std::filesystem::exists(data / "OSM" / settings.osm_file)) {
            std::cout << name << ": not checked, no " << settings.osm_file << "\n";
            continue;
        }
        std::ostringstream grid;
        grid << settings.tile_lat_minutes << "x" << settings.tile_lon_minutes;
        const std::set<Tile> tiles = expected_tiles(data / "OSM" / settings.osm_file, settings);
        std::size_t missing = 0;
        for (const auto& [row, col] : tiles) {
            const std::string file = std::to_string(row) + "_" + std::to_string(col) + ".json.gz";
            if (std::filesystem::exists(data / "regions" / grid.str() / file)) continue;
            std::cout << "missing: " << grid.str() << "/" << file << "\n";
            ++missing;
        }
        std::cout << name << ": " << tiles.size() << " tiles, " << missing << " missing\n";
        CHECK(missing == 0);
        ++checked;
    }
    CHECK(checked > 0);
}

int main() {
    RUN(test_every_tile_is_there);
    return test_report();
}
