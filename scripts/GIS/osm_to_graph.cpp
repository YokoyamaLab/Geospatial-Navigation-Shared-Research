#include "scripts/GIS/osm_to_graph.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>

#include "GIS/osm_translator.hpp"
#include "Readers/geospatial_region_reader.hpp"
#include "Savers/region_saver.hpp"
#include "project_path.hpp"
#include "scripts/script.hpp"

namespace geospatial {

// Size of a zone: as many whole tiles as fit in `minutes`, at least one.
static double zone_minutes(double tile_minutes, double minutes) {
    return tile_minutes * std::max(1.0, std::floor(minutes / tile_minutes));
}

static Graph translate_zone(const OsmZone& zone) {
    Graph graph;
    for (const Path& file : zone.files) {
        graph = OsmTranslator(file).translate(std::move(graph));
        std::filesystem::remove(file);
    }
    return graph;
}

bool osm_to_graph(const std::filesystem::path& data, const std::filesystem::path& query, std::size_t max_bytes) {
    GeospatialRegionSettings settings = GeospatialRegionReader(query).read();
    const Box box{settings.min_lat, settings.min_lon, settings.max_lat, settings.max_lon};
    const Path temporary = data / "OSM" / "temporary";
    inside_project(temporary);
    std::filesystem::remove_all(temporary);
    const std::vector<OsmZone> zones =
        sort_by_zone(data / "OSM" / settings.osm_file, box, zone_minutes(settings.tile_lat_minutes, 20),
                     zone_minutes(settings.tile_lon_minutes, 30), temporary, max_bytes);  // a quarter of the JIS 1st mesh

    bool saved = true;
    for (std::size_t i = 0; i < zones.size() && saved; ++i) {
        const Graph graph = translate_zone(zones[i]);
        std::cout << "zone " << i + 1 << "/" << zones.size() << ": " << graph.nodes().size() << " nodes, "
                  << graph.edges().size() << " edges" << std::endl;
        settings.min_lat = zones[i].box.min_lat;
        settings.min_lon = zones[i].box.min_lon;
        settings.max_lat = zones[i].box.max_lat;
        settings.max_lon = zones[i].box.max_lon;
        saved = RegionSaver(data / "regions", settings).save(graph);
    }
    std::filesystem::remove_all(temporary);
    std::cout << (saved ? "tiles saved in " : "cannot write the tiles in ") << (data / "regions").string() << "\n";
    return saved;
}

static const AddScript added({"osm_to_graph", {"osmtograph"}, [](const Path& data, const std::vector<Path>& queries) {
    return osm_to_graph(data, queries[0]);
}});

}  // namespace geospatial
