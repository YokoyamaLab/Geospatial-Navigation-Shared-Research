#include "scripts/GIS/osm_to_graph.hpp"

#include <iostream>

#include "GIS/osm_translator.hpp"
#include "Readers/geospatial_region_reader.hpp"
#include "Savers/region_saver.hpp"

namespace geospatial {

// Script OSM -> Graph: reads the geospatial region query, translates the box of the .pbf it names (in <data>/OSM)
// into a Graph, then saves the Graph as tiles in <data>/regions. Prints what it did. Returns false if a tile
// cannot be written; throws if the query or the .pbf cannot be read.
bool osm_to_graph(const std::filesystem::path& data, const std::filesystem::path& query) {
    const GeospatialRegionSettings settings = GeospatialRegionReader(query).read();
    const Box box{settings.min_lat, settings.min_lon, settings.max_lat, settings.max_lon};
    const Graph graph = OsmTranslator(data / "OSM" / settings.osm_file, box).translate(Graph{});
    std::cout << settings.osm_file << " -> graph: " << graph.nodes().size() << " nodes, " << graph.edges().size()
              << " edges, " << graph.ways.size() << " ways, " << graph.relations.size() << " relations\n";

    const bool saved = RegionSaver(data / "regions", settings).save(graph);
    std::cout << (saved ? "tiles saved in " : "cannot write the tiles in ") << (data / "regions").string() << "\n";
    return saved;
}

}  // namespace geospatial
