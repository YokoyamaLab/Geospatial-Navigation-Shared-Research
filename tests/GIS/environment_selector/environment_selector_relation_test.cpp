// Relation test of PhysicalEnvironmentReader::read() and EnvironmentSelector::translate(): the settings
// written by hand in a JSON select the environment.

#include "GIS/environment_selector.hpp"
#include "GIS/environment_selector/full_environment.hpp"
#include "Readers/physical_environment_reader.hpp"
#include "Readers/write_json.hpp"
#include "test_support.hpp"

using namespace geospatial;

// read() then translate(): the footway and the parkings asked in the JSON, then the largest connected
// component (the footway: the parking 5 is linked to nothing), with lengths and positions only.
static void test_read_then_translate() {
    const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader(write_json("environment_selector_relation.json", R"({
        "script": "physical_environment",
        "version": 1,
        "experiment": "test", "region": "selector",
        "min_lat": 35.0, "min_lon": 139.0, "max_lat": 42.0, "max_lon": 146.0,
        "edges": ["highway=footway"],
        "nodes": ["amenity=parking"],
        "edge_length": true, "edge_osm_id": false, "edge_tags": [], "edge_meta": false, "edge_relations": false,
        "node_position": true, "node_osm_id": false, "node_tags": [], "node_meta": false, "node_relations": false
    })")).read();
    const PhysicalEnvironment selected = EnvironmentSelector(settings).translate(full_environment());

    CHECK(selected.edges().size() == 1 && selected.edge(13) != nullptr);
    CHECK(selected.edge(13)->length_m == 150.0 && selected.edge(13)->tags.empty() && selected.edge(13)->osm_way_id == 0);
    CHECK(selected.nodes().size() == 2 && selected.node(5) == nullptr);  // 3 and 4 by the footway
    CHECK(selected.node(3) != nullptr && selected.node(3)->lat == 38.0 && selected.node(3)->osm_id == 0);
}

int main() {
    RUN(test_read_then_translate);
    return test_report();
}
