#ifndef READERS_PHYSICAL_ENVIRONMENT_READER_HPP
#define READERS_PHYSICAL_ENVIRONMENT_READER_HPP

#include <filesystem>
#include <string>
#include <vector>

#include "Readers/generic_reader.hpp"

namespace geospatial {

// Settings of one physical environment (an area, built from data/regions and saved in data/area):
// its name, the area, which edges and nodes to keep, and which data of the Graph (src/Structures/graph.hpp)
// to take for them. An edge has no OSM data of its own: it takes the data of its way.
struct PhysicalEnvironmentSettings {
    std::string experiment;               // name of the experiment, e.g. "basic"
    std::string region;                   // name of the place, e.g. "tokyo_station": saved as <experiment>_<region>.json

    double min_lat = 0;                   // area, in degrees
    double min_lon = 0;
    double max_lat = 0;
    double max_lon = 0;

    std::vector<std::string> edges;       // "key=value": keeps the edges whose way has one of these tags
    std::vector<std::string> nodes;       // "key=value": keeps the nodes having one of these tags

    bool edge_length = false;             // Edge::length_m
    bool edge_osm_id = false;             // Edge::osm_way_id
    std::vector<std::string> edge_tags;   // keys of the way's tags, or "*" for every key
    bool edge_meta = false;               // the way's OsmMeta
    bool edge_relations = false;          // the way's relations

    bool node_position = false;           // Node::lat, Node::lon
    bool node_osm_id = false;             // Node::osm.osm_id
    std::vector<std::string> node_tags;   // keys of Node::osm.tags, or "*" for every key
    bool node_meta = false;               // Node::osm.meta
    bool node_relations = false;          // Node::osm.relations
};

// Reads the physical environment query ("script": "physical_environment", "version": 1).
// Use: PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader(file).read();
class PhysicalEnvironmentReader : public GenericReader {
public:
    // Opens `file` and checks its "script" and "version".
    explicit PhysicalEnvironmentReader(const std::filesystem::path& file);

    // Returns every setting of the file, checked; throws on the first error.
    PhysicalEnvironmentSettings read();

private:
    // Returns the name at `key`, usable in a file name: not empty, only letters, digits, '_' and '-'.
    std::string get_name(const std::string& key);

    // Returns the list of OSM tags at `key`, each checked to be written "key=value".
    std::vector<std::string> get_tags(const std::string& key);

    // Returns the list of OSM tag keys at `key`: keys only (not empty, no "="), or "*" alone for every key.
    std::vector<std::string> get_tag_keys(const std::string& key);
};

}  // namespace geospatial

#endif  // READERS_PHYSICAL_ENVIRONMENT_READER_HPP
