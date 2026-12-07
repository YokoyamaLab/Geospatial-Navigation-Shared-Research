// Unit test of src/Readers/physical_environment_reader.cpp.

#include "Readers/physical_environment_reader.hpp"
#include "Readers/write_json.hpp"
#include "test_support.hpp"

#include <stdexcept>

using namespace geospatial;

// Writes a physical environment query with the names `names`, the area `area`, the "edges" `edges` and the
// "edge_tags" `edge_tags`.
static std::filesystem::path file_with(const std::string& name, const std::string& names, const std::string& area,
                                       const std::string& edges, const std::string& edge_tags) {
    return write_json(name, R"({
        "script": "physical_environment",
        "version": 1,
        )" + names + R"(,
        )" + area + R"(,
        "edges": [)" + edges + R"(],
        "nodes": ["amenity=parking"],
        "edge_length": true,
        "edge_osm_id": false,
        "edge_tags": [)" + edge_tags + R"(],
        "edge_meta": false,
        "edge_relations": true,
        "node_position": true,
        "node_osm_id": false,
        "node_tags": ["*"],
        "node_meta": true,
        "node_relations": false
    })");
}

static const std::string basic = R"("experiment": "basic", "region": "tokyo")";
static const std::string tokyo = R"("min_lat": 35.52, "min_lon": 139.56, "max_lat": 35.82, "max_lon": 139.92)";
static const std::string some_edges = R"("highway=motorway", "highway=residential", "railway=rail")";
static const std::string some_keys = R"("maxspeed", "width", "incline")";

// PhysicalEnvironmentReader(): opens a good file; refuses a file of another script.
static void test_constructor() {
    PhysicalEnvironmentReader reader(file_with("physical_environment_open.json", basic, tokyo, some_edges, some_keys));
    CHECK_THROWS(PhysicalEnvironmentReader(write_json("physical_environment_other.json",
                                                      R"({"script": "geospatial_region", "version": 1})")),
                 std::runtime_error);
}

// Returns true if reading `file` throws.
static bool read_throws(const std::filesystem::path& file) {
    try {
        PhysicalEnvironmentReader(file).read();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// read(): reads a good file; refuses an empty experiment, a region holding a character that cannot go in a
// file name, a missing region, min >= max, a latitude or longitude out of range, an edge tag not written
// key=value, an empty tag key, a tag key written key=value, and "*" mixed with other keys.
static void test_read() {
    const PhysicalEnvironmentSettings settings =
        PhysicalEnvironmentReader(file_with("physical_environment_ok.json", basic, tokyo, some_edges, some_keys)).read();
    CHECK(settings.experiment == "basic" && settings.region == "tokyo");
    CHECK(settings.min_lat == 35.52 && settings.max_lat == 35.82);
    CHECK(settings.min_lon == 139.56 && settings.max_lon == 139.92);
    CHECK(settings.edges.size() == 3 && settings.edges[2] == "railway=rail");
    CHECK(settings.nodes.size() == 1 && settings.nodes[0] == "amenity=parking");
    CHECK(settings.edge_length && !settings.edge_osm_id && !settings.edge_meta && settings.edge_relations);
    CHECK(settings.edge_tags.size() == 3 && settings.edge_tags[0] == "maxspeed");
    CHECK(settings.node_position && !settings.node_osm_id && settings.node_meta && !settings.node_relations);
    CHECK(settings.node_tags.size() == 1 && settings.node_tags[0] == "*");

    const std::string no_experiment = R"("experiment": "", "region": "tokyo")";
    const std::string slash_region = R"("experiment": "basic", "region": "tokyo/chiyoda")";
    const std::string dot_region = R"("experiment": "basic", "region": "..")";
    const std::string no_region = R"("experiment": "basic")";
    const std::string dash_underscore = R"("experiment": "run-2", "region": "tokyo_station")";
    CHECK(read_throws(file_with("pe_no_experiment.json", no_experiment, tokyo, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_slash_region.json", slash_region, tokyo, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_dot_region.json", dot_region, tokyo, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_no_region.json", no_region, tokyo, some_edges, some_keys)));
    CHECK(!read_throws(file_with("pe_dash_underscore.json", dash_underscore, tokyo, some_edges, some_keys)));

    const std::string lat_swapped = R"("min_lat": 35.82, "min_lon": 139.56, "max_lat": 35.52, "max_lon": 139.92)";
    const std::string lon_swapped = R"("min_lat": 35.52, "min_lon": 139.92, "max_lat": 35.82, "max_lon": 139.56)";
    const std::string lat_past_90 = R"("min_lat": 35.52, "min_lon": 139.56, "max_lat": 95.00, "max_lon": 139.92)";
    const std::string lon_past_180 = R"("min_lat": 35.52, "min_lon": 139.56, "max_lat": 35.82, "max_lon": 190.0)";
    CHECK(read_throws(file_with("pe_lat_swapped.json", basic, lat_swapped, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_lon_swapped.json", basic, lon_swapped, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_lat_past_90.json", basic, lat_past_90, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_lon_past_180.json", basic, lon_past_180, some_edges, some_keys)));
    CHECK(read_throws(file_with("pe_no_equal.json", basic, tokyo, R"("highway")", some_keys)));
    CHECK(read_throws(file_with("pe_no_key.json", basic, tokyo, R"("=primary")", some_keys)));
    CHECK(read_throws(file_with("pe_no_value.json", basic, tokyo, R"("highway=")", some_keys)));
    CHECK(read_throws(file_with("pe_key_value.json", basic, tokyo, some_edges, R"("maxspeed=50")")));
    CHECK(read_throws(file_with("pe_empty_key.json", basic, tokyo, some_edges, R"("")")));
    CHECK(read_throws(file_with("pe_star_mixed.json", basic, tokyo, some_edges, R"("*", "maxspeed")")));
}

int main() {
    RUN(test_constructor);
    RUN(test_read);
    return test_report();
}
