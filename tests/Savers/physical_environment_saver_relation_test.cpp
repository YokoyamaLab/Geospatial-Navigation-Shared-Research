// Relation test of PhysicalEnvironmentReader::read() and PhysicalEnvironmentSaver::save(): the query names the
// saved file and fills its header.

#include "GIS/environment_selector/full_environment.hpp"
#include "Readers/physical_environment_reader.hpp"
#include "Readers/write_json.hpp"
#include "Savers/physical_environment_saver.hpp"
#include "test_support.hpp"

#include <fstream>

using namespace geospatial;

// read() then save(): the file is <experiment>_<region>.json and its header holds the names and the area of
// the query.
static void test_read_then_save() {
    const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader(write_json("physical_environment_saver_relation.json", R"({
        "script": "physical_environment",
        "version": 1,
        "experiment": "run-1", "region": "tokyo_station",
        "min_lat": 35.678, "min_lon": 139.762, "max_lat": 35.688, "max_lon": 139.772,
        "edges": ["highway=primary"], "nodes": [],
        "edge_length": true, "edge_osm_id": false, "edge_tags": [], "edge_meta": false, "edge_relations": false,
        "node_position": true, "node_osm_id": false, "node_tags": [], "node_meta": false, "node_relations": false
    })")).read();
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "physical_environment_saver_relation_test";
    std::filesystem::remove_all(folder);
    const PhysicalEnvironmentSaver saver(folder, settings);
    CHECK(saver.save(full_environment()));

    CHECK(saver.file() == folder / "run-1_tokyo_station.json" && std::filesystem::exists(saver.file()));
    const nlohmann::json area = nlohmann::json::parse(std::ifstream(saver.file())).at("area");
    CHECK(area.at("experiment") == "run-1" && area.at("region") == "tokyo_station");
    CHECK(area.at("min_lat") == 35.678 && area.at("max_lon") == 139.772);
}

int main() {
    RUN(test_read_then_save);
    return test_report();
}
