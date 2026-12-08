// Component tests: OsmTranslator::translate on the .pbf files of fixtures/.
#include "GIS/osm_translator.hpp"
#include "test_support.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

using namespace geospatial;

namespace {

// Returns the GeoId of the node with this OSM id.
GeoId by_osm_id(const Graph& g, std::int64_t osm_id) {
    for (const auto& [id, node] : g.nodes())
        if (node.osm.osm_id == osm_id) return id;
    return static_cast<GeoId>(-1);
}

void test_translate() {
    Graph g = OsmTranslator(TEST_FIXTURES_DIR "/tiny.osm.pbf").translate(Graph{});
    CHECK(g.nodes().size() == 4);
    CHECK(g.edges().size() == 6);  // way 10: 2 segments, way 11: 1 segment with both nodes known; both directions
    CHECK(g.ways.at(10).edges.size() == 4 && g.ways.at(11).edges.size() == 2);
    CHECK(g.ways.at(10).osm.tags.at("oneway") == "yes");  // kept as a tag; edges still go both ways
    const Node* parking = g.node(by_osm_id(g, 4));
    CHECK(parking->osm.tags.at("amenity") == "parking");
    CHECK(parking->osm.relations.size() == 1 && parking->osm.relations[0].relation_id == 20);
    CHECK(g.relations.at(20).osm.relations.size() == 1);  // member of relation 21
}

void test_translate_bad_files() {
    CHECK_THROWS(OsmTranslator("no/such/file.osm.pbf").translate(Graph{}), std::runtime_error);
    CHECK_THROWS(OsmTranslator(TEST_FIXTURES_DIR "/broken.osm.pbf").translate(Graph{}), std::runtime_error);
}

void test_translate_keeps_existing_graph() {
    Graph g;
    const GeoId mine = g.add_node(35.0, 139.0);  // added before, not from OSM
    const Node* mine_before = g.node(mine);
    g = OsmTranslator(TEST_FIXTURES_DIR "/tiny.osm.pbf").translate(std::move(g));
    CHECK(g.nodes().size() == 5);
    CHECK(g.node(mine) == mine_before && mine_before->lat == 35.0);  // same object, pointer still valid
}

// tiny_v2: node 1 moved, node 4 got a name, way 10 lost node 2, relation 20 stops at node 1 instead of node 4.
void test_translate_updates() {
    Graph g = OsmTranslator(TEST_FIXTURES_DIR "/tiny.osm.pbf").translate(Graph{});
    const GeoId n1 = by_osm_id(g, 1);
    g = OsmTranslator(TEST_FIXTURES_DIR "/tiny_v2.osm.pbf").translate(std::move(g));
    CHECK(g.nodes().size() == 4 && by_osm_id(g, 1) == n1);  // updated, not added again
    CHECK(std::abs(g.node(n1)->lat - 35.6805) < 1e-7 && g.node(n1)->osm.meta.version == 4);
    CHECK(g.node(by_osm_id(g, 4))->osm.tags.at("name") == "P1");
    CHECK(g.edges().size() == 4);  // way 10: 1 segment now, way 11: unchanged; both directions
    CHECK(g.ways.at(10).edges.size() == 2 && g.ways.at(11).edges.size() == 2);
    CHECK(g.node(by_osm_id(g, 2))->out_edges.empty());
    const Edge* e13 = g.node(n1)->out_edges.at(0);
    const Node* n3 = g.node(by_osm_id(g, 3));
    CHECK(e13->target == n3 && e13->length_m == haversine_m(g.node(n1)->lat, g.node(n1)->lon, n3->lat, n3->lon));
    CHECK(g.node(by_osm_id(g, 4))->osm.relations.empty());
    CHECK(g.node(n1)->osm.relations.size() == 1 && g.node(n1)->osm.relations[0].relation_id == 20);
    CHECK(g.ways.at(11).osm.relations.size() == 1);        // still member of 20, once
    CHECK(g.relations.at(20).osm.relations.size() == 1);  // still member of 21, once
    for (const auto& [id, edge] : g.edges()) CHECK(g.way_of(id) != nullptr);
}

// tiny with a box: the nodes inside it, the ways touching them, the nodes outside directly linked to them, and every
// relation.
void test_translate_box() {
    const Box without_4{35.679, 139.759, 35.6815, 139.7615};  // nodes 1, 2, 3
    Graph g = OsmTranslator(TEST_FIXTURES_DIR "/tiny.osm.pbf", without_4).translate(Graph{});
    CHECK(g.nodes().size() == 4);  // 4 is outside, but linked to 3
    const Node* neighbour = g.node(by_osm_id(g, 4));
    CHECK(neighbour != nullptr && neighbour->osm.tags.at("amenity") == "parking" && neighbour->osm.relations.size() == 1);
    CHECK(g.ways.size() == 2 && g.edges().size() == 6);
    CHECK(g.ways.at(11).edges.size() == 2 && g.ways.at(11).osm.relations.size() == 1);
    CHECK(g.relations.size() == 2);

    const Box only_4{35.6815, 139.7615, 35.683, 139.763};
    g = OsmTranslator(TEST_FIXTURES_DIR "/tiny.osm.pbf", only_4).translate(Graph{});
    CHECK(g.nodes().size() == 2 && by_osm_id(g, 3) != static_cast<GeoId>(-1));  // 4 and its neighbour 3, not 2
    CHECK(g.ways.size() == 1 && g.ways.count(11) == 1);  // way 10 has no node inside: skipped
    CHECK(g.edges().size() == 2);

    const Box nowhere{0.0, 0.0, 1.0, 1.0};
    g = OsmTranslator(TEST_FIXTURES_DIR "/tiny.osm.pbf", nowhere).translate(Graph{});
    CHECK(g.nodes().empty() && g.ways.empty() && g.edges().empty());
    CHECK(g.relations.size() == 2);  // relations are always kept
}

// Two zones, border between nodes 3 and 4: each one has its nodes, the neighbour and the relations, even written
// one element per file.
void test_sort_by_zone() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "sort_by_zone_test";
    for (const std::size_t max_bytes : {std::size_t{0}, std::size_t{1'000'000}}) {
        std::filesystem::remove_all(folder);
        const std::vector<OsmZone> zones = sort_by_zone(TEST_FIXTURES_DIR "/tiny.osm.pbf", Box{}, 2.14089, 60, folder, max_bytes);
        CHECK(zones.size() == 2);
        if (zones.size() != 2) return;
        CHECK((zones[0].files.size() == 1) == (max_bytes > 0));
        CHECK(in_box(zones[0].box, 35.681, 139.761) && !in_box(zones[0].box, 35.682, 139.762));
        CHECK(in_box(zones[1].box, 35.682, 139.762) && !in_box(zones[1].box, 35.681, 139.761));
        CHECK(!in_box(zones[0].box, 35.681, 140.0));  // the border is in the next zone

        Graph south;
        for (const auto& file : zones[0].files) south = OsmTranslator(file).translate(std::move(south));
        CHECK(south.nodes().size() == 4 && south.edges().size() == 6 && south.ways.size() == 2);
        Graph north;
        for (const auto& file : zones[1].files) north = OsmTranslator(file).translate(std::move(north));
        CHECK(north.nodes().size() == 2 && north.edges().size() == 2 && north.ways.size() == 1);
        CHECK(north.relations.size() == 2 && north.relations.at(20).osm.relations.size() == 1);
    }

    const Box nodes_1_2{35.679, 139.759, 35.6815, 139.7605};
    const std::vector<OsmZone> small = sort_by_zone(TEST_FIXTURES_DIR "/tiny.osm.pbf", nodes_1_2, 40, 60, folder, 1'000'000);
    CHECK(small.size() == 1);
    const Graph graph = OsmTranslator(small.at(0).files.at(0)).translate(Graph{});
    CHECK(graph.nodes().size() == 3 && graph.ways.size() == 1 && graph.relations.empty());  // 3 is the neighbour of 2
    CHECK(sort_by_zone(TEST_FIXTURES_DIR "/tiny.osm.pbf", Box{0, 0, 1, 1}, 40, 60, folder, 1'000'000).empty());
}

}  // namespace

int main() {
    RUN(test_translate);
    RUN(test_translate_box);
    RUN(test_translate_bad_files);
    RUN(test_translate_keeps_existing_graph);
    RUN(test_translate_updates);
    RUN(test_sort_by_zone);
    return test_report();
}
