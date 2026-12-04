#ifndef GIS_TRANSLATOR_HPP
#define GIS_TRANSLATOR_HPP

#include "Structures/graph.hpp"

// Common shape of every translator: it takes a graph and returns it processed with the data of
// one source (OSM, Flickr, ...). A new source = a new class deriving from Translator that
// redefines translate(); the settings of the source (file path, API key, ...) go in its
// constructor, so every translator is called the same way:
//
//     graph = OsmTranslator("data/OSM/kanto.osm.pbf").translate(std::move(graph));
//     graph = FlickrTranslator(...).translate(std::move(graph));

namespace geospatial {

class Translator {
public:
    virtual ~Translator() = default;

    // Returns the graph, processed with the data of this translator's source.
    virtual Graph translate(Graph graph) const = 0;
};

}  // namespace geospatial

#endif  // GIS_TRANSLATOR_HPP
