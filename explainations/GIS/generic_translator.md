# generic_translator — the generic class of the translators

Code: `src/GIS/generic_translator.hpp` (header only) · Tests: `tests/GIS/generic_translator/generic_translator_unit_test.cpp`

## What it is

Every translator inherits from `GenericTranslator<Structure>`, like every loader inherits from
`GenericLoader` and every saver from `GenericSaver`. A translator takes a structure and returns it
processed: **the same structure in and out**. The structure is given between `< >`:

| Translator | Inherits from | In → out |
| --- | --- | --- |
| [`OsmTranslator`](osm_translator.md) | `GenericTranslator<Graph>` | graph → graph with the OSM data of a `.pbf` |
| [`EnvironmentSelector`](environment_selector.md) | `GenericTranslator<PhysicalEnvironment>` | physical environment → physical environment with only what is asked |

The settings of a translator (file path, settings JSON, …) go in its constructor, so every translator
is called the same way:

```cpp
graph = OsmTranslator("data/OSM/kanto.osm.pbf").translate(std::move(graph));
environment = EnvironmentSelector(settings).translate(std::move(environment));
```

The structure is passed with `std::move`: nothing is copied, and the pointers inside it stay valid.
Translators of the same structure chain:

```mermaid
flowchart LR
  G0["Graph"] --> T1["OsmTranslator"] --> G1["Graph + OSM"] --> T2["FlickrTranslator (later)"] --> G2["Graph + OSM + Flickr"]
```

## Function

| Function | Input | Output |
| --- | --- | --- |
| `translate(structure)` | a structure (`Graph`, `PhysicalEnvironment`) | the same structure, processed; each translator redefines it |

## Add a translator (example: Flickr)

1. `src/GIS/flickr_translator.hpp/.cpp`: `class FlickrTranslator : public GenericTranslator<Graph>`,
   with its settings in the constructor and `Graph translate(Graph graph) const override;`.
   Add the `.cpp` to `add_library(gis ...)` in `CMakeLists.txt`.
2. `tests/GIS/flickr_translator/`: its tests, and their blocks in `CMakeLists.txt` (labels `gis;...`).
3. `explainations/GIS/flickr_translator.md`: what it adds to the graph.

A translator of a new structure uses `GenericTranslator<NewStructure>`: nothing else changes.
