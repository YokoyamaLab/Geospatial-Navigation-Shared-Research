#include "Readers/physical_environment_reader.hpp"

#include <cctype>

namespace geospatial {

// Opens `file` and checks its "script" and "version".
PhysicalEnvironmentReader::PhysicalEnvironmentReader(const std::filesystem::path& file)
    : GenericReader(file, "physical_environment", 1) {}

// Returns every setting of the file, checked; throws on the first error.
PhysicalEnvironmentSettings PhysicalEnvironmentReader::read() {
    PhysicalEnvironmentSettings settings;
    settings.experiment = get_name("experiment");
    settings.region = get_name("region");

    settings.min_lat = get<double>("min_lat");
    settings.min_lon = get<double>("min_lon");
    settings.max_lat = get<double>("max_lat");
    settings.max_lon = get<double>("max_lon");
    check_box(settings.min_lat, settings.min_lon, settings.max_lat, settings.max_lon);

    settings.edges = get_tags("edges");
    settings.nodes = get_tags("nodes");

    settings.edge_length = get<bool>("edge_length");
    settings.edge_osm_id = get<bool>("edge_osm_id");
    settings.edge_tags = get_tag_keys("edge_tags");
    settings.edge_meta = get<bool>("edge_meta");
    settings.edge_relations = get<bool>("edge_relations");

    settings.node_position = get<bool>("node_position");
    settings.node_osm_id = get<bool>("node_osm_id");
    settings.node_tags = get_tag_keys("node_tags");
    settings.node_meta = get<bool>("node_meta");
    settings.node_relations = get<bool>("node_relations");

    return settings;
}

// Returns the name at `key`, usable in a file name: not empty, only letters, digits, '_' and '-'.
std::string PhysicalEnvironmentReader::get_name(const std::string& key) {
    const std::string name = get<std::string>(key);
    if (name.empty()) fail(key, "must not be empty");
    for (const char c : name)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-')
            fail(key, "\"" + name + "\" must hold only letters, digits, '_' and '-'");
    return name;
}

// Returns the list of OSM tags at `key`, each checked to be written "key=value".
std::vector<std::string> PhysicalEnvironmentReader::get_tags(const std::string& key) {
    const std::vector<std::string> tags = get<std::vector<std::string>>(key);
    for (const std::string& tag : tags) {
        const std::size_t equal = tag.find('=');
        if (equal == std::string::npos || equal == 0 || equal + 1 == tag.size())
            fail(key, "\"" + tag + "\" must be written key=value, e.g. \"highway=motorway\"");
    }
    return tags;
}

// Returns the list of OSM tag keys at `key`: keys only (not empty, no "="), or "*" alone for every key.
std::vector<std::string> PhysicalEnvironmentReader::get_tag_keys(const std::string& key) {
    const std::vector<std::string> keys = get<std::vector<std::string>>(key);
    for (const std::string& tag_key : keys) {
        if (tag_key.empty() || tag_key.find('=') != std::string::npos)
            fail(key, "\"" + tag_key + "\" must be a tag key only, e.g. \"maxspeed\"");
        if (tag_key == "*" && keys.size() > 1) fail(key, "\"*\" (every key) must be alone");
    }
    return keys;
}

}  // namespace geospatial
