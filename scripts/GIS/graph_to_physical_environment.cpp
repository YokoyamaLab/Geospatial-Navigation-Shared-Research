#include "scripts/GIS/graph_to_physical_environment.hpp"

#include <iostream>
#include <utility>

#include "GIS/environment_selector.hpp"
#include "Loaders/physical_environment_loader.hpp"
#include "Readers/geospatial_region_reader.hpp"
#include "Readers/physical_environment_reader.hpp"
#include "Savers/physical_environment_saver.hpp"
#include "scripts/script.hpp"

namespace geospatial {

// Script Graph -> physical environment: reads the geospatial region query (size of the tiles) and the physical
// environment query, loads the area from the tiles of <data>/regions, keeps what is asked (EnvironmentSelector)
// and saves it in <data>/area/<experiment>_<region>.json. Prints what it did. Returns false if the file cannot
// be written; throws if a query or a tile cannot be read.
bool graph_to_physical_environment(const std::filesystem::path& data, const std::filesystem::path& region_query,
                                   const std::filesystem::path& environment_query) {
    const GeospatialRegionSettings region = GeospatialRegionReader(region_query).read();
    const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader(environment_query).read();

    PhysicalEnvironment environment = PhysicalEnvironmentLoader(data / "regions", region)
                                          .load(settings.min_lat, settings.min_lon, settings.max_lat, settings.max_lon);
    std::cout << "area loaded: " << environment.nodes().size() << " nodes, " << environment.edges().size() << " edges\n";
    environment = EnvironmentSelector(settings).translate(std::move(environment));
    std::cout << "kept: " << environment.nodes().size() << " nodes, " << environment.edges().size() << " edges\n";

    const PhysicalEnvironmentSaver saver(data / "area", settings);
    const bool saved = saver.save(environment);
    std::cout << (saved ? "saved in " : "cannot write ") << saver.file().string() << "\n";
    return saved;
}

static const AddScript added({"graph_to_physical_environment", {"graphtope", "osmtograph"},
                              [](const Path& data, const std::vector<Path>& queries) {
    return graph_to_physical_environment(data, queries[1], queries[0]);
}});

}  // namespace geospatial
