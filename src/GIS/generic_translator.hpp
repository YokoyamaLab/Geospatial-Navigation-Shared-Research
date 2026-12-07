#ifndef GIS_GENERIC_TRANSLATOR_HPP
#define GIS_GENERIC_TRANSLATOR_HPP

// Details: explainations/GIS/generic_translator.md

namespace geospatial {

// Generic class of the translators: takes a structure and returns it processed, the same structure in
// and out (Graph -> Graph, PhysicalEnvironment -> PhysicalEnvironment). Every translator inherits from
// it with its structure; its settings (file path, settings JSON, ...) go in its constructor:
//     graph = OsmTranslator("data/OSM/kanto.osm.pbf").translate(std::move(graph));
//     environment = EnvironmentSelector(settings).translate(std::move(environment));
template <class Structure>
class GenericTranslator {
public:
    virtual ~GenericTranslator() = default;

    // Returns `structure`, processed by this translator.
    virtual Structure translate(Structure structure) const = 0;
};

}  // namespace geospatial

#endif  // GIS_GENERIC_TRANSLATOR_HPP
