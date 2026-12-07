// Unit test of src/GIS/generic_translator.hpp: two small translators of test, one per structure,
// used through the generic class.

#include "GIS/generic_translator.hpp"
#include "Structures/graph.hpp"
#include "Structures/physical_environment.hpp"
#include "test_support.hpp"

#include <utility>

using namespace geospatial;

// Translator of test on graphs: adds one node at (lat, lon).
class AddGraphNode : public GenericTranslator<Graph> {
public:
    // Keeps the position of the node to add.
    AddGraphNode(double lat, double lon) : lat_(lat), lon_(lon) {}

    // Returns `graph` with one more node.
    Graph translate(Graph graph) const override {
        graph.add_node(lat_, lon_);
        return graph;
    }

private:
    double lat_;
    double lon_;
};

// Translator of test on physical environments: adds the node `id`.
class AddEnvironmentNode : public GenericTranslator<PhysicalEnvironment> {
public:
    // Keeps the id of the node to add.
    explicit AddEnvironmentNode(GeoId id) : id_(id) {}

    // Returns `environment` with one more node.
    PhysicalEnvironment translate(PhysicalEnvironment environment) const override {
        environment.add_node(id_, 35.68, 139.76);
        return environment;
    }

private:
    GeoId id_;
};

// translate(): called through the generic class, on a graph and on a physical environment; translators of
// the same structure chain, and the structure is moved, not copied (a pointer taken before stays valid).
static void test_translate() {
    const AddGraphNode tokyo(35.68, 139.76);
    const AddGraphNode osaka(34.69, 135.50);
    const GenericTranslator<Graph>& first = tokyo;
    const GenericTranslator<Graph>& second = osaka;
    Graph graph = second.translate(first.translate(Graph{}));
    CHECK(graph.nodes().size() == 2);
    const Node* kept = graph.node(0);
    graph = first.translate(std::move(graph));
    CHECK(graph.nodes().size() == 3 && graph.node(0) == kept);

    const AddEnvironmentNode add(7);
    const GenericTranslator<PhysicalEnvironment>& generic = add;
    const PhysicalEnvironment environment = generic.translate(PhysicalEnvironment{});
    CHECK(environment.nodes().size() == 1 && environment.node(7) != nullptr);
}

int main() {
    RUN(test_translate);
    return test_report();
}
