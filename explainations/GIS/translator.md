# translator — common shape of every translator

Code: `src/GIS/translator.hpp` (interface only: tested through each translator)

## Purpose

A translator takes a graph and returns it processed with the data of one source.
Every source (OSM today, Flickr later) uses the same shape, so translators can be swapped or
chained without touching the rest of the system.

```mermaid
flowchart LR
  G0["Graph"] --> T1["OsmTranslator"] --> G1["Graph + OSM"] --> T2["FlickrTranslator (later)"] --> G2["Graph + OSM + Flickr"]
```

## The shape

```cpp
class Translator {
public:
    virtual ~Translator() = default;
    virtual Graph translate(Graph graph) const = 0;  // graph in, processed graph out
};
```

| | |
| --- | --- |
| Input | a `Graph` (empty or already filled by another translator) |
| Output | the same `Graph`, processed with the source's data |
| Settings | in the constructor of each translator (file path, API key, ...) |

The graph is passed with `std::move`: nothing is copied, and the pointers inside it stay valid.

```cpp
Graph g;
g = OsmTranslator("data/OSM/kanto.osm.pbf").translate(std::move(g));
```

## Adding a new translator (example: Flickr)

1. `src/GIS/flickr_translator.hpp`: declare the class.

   ```cpp
   class FlickrTranslator : public Translator {
   public:
       explicit FlickrTranslator(std::filesystem::path photos);  // settings of the source
       Graph translate(Graph graph) const override;
   private:
       std::filesystem::path photos_;
   };
   ```

2. `src/GIS/flickr_translator.cpp`: redefine `translate`.

   ```cpp
   Graph FlickrTranslator::translate(Graph graph) const {
       // read photos_, then add or update nodes / edges / tags of `graph`
       return graph;
   }
   ```

3. `CMakeLists.txt`: add the `.cpp` to `add_library(gis ...)` and register its tests (`LABELS "gis;unit"`).
4. `tests/GIS/flickr_translator/flickr_translator_unit_test.cpp`: test it on a small fixture.
5. `explainations/GIS/flickr_translator.md`: describe what it adds to the graph.

Nothing else changes: whatever calls a `Translator` works with the new one.

## Example

`OsmTranslator` ([osm_translator.md](osm_translator.md)) is the first implementation.
