# osm_to_graph — script OSM → Graph → tiles of data/regions

Code: `scripts/GIS/osm_to_graph.hpp/.cpp` · Tests: `tests/scripts/GIS/osm_to_graph_e2e_test.cpp` · Query: `data/query/geospatial_region_basic.json`

## What it is

The first line of the GIS: it reads its query, translates the `.pbf` it names into a [graph](../../Structures/graph.md)
(only the box of the query), and saves the graph as tiles in `data/regions/`.

```
main processing osm-to-graph geospatial_region_basic.json
```

```mermaid
flowchart LR
  Q["data/query/<br/>geospatial_region_basic.json"] --> R["GeospatialRegionReader<br/>osm_file, box, tile size"]
  O["data/OSM/<br/>kanto-261203.osm.pbf"] --> T["OsmTranslator<br/>nodes inside the box"]
  R --> T
  T --> G["Graph"]
  G --> S["RegionSaver"]
  R --> S
  S --> F["data/regions/40x60/<br/>53_139.json ..."]
```

| | |
| --- | --- |
| Input | the query (file name in `data/query/`), the `.pbf` of `data/OSM/` it names |
| Output | the tiles in `data/regions/<lat minutes>x<lon minutes>/<row>_<col>.json`, and a summary printed |
| Returns | `true` if every tile was written; throws if the query or the `.pbf` cannot be read |

Function: `osm_to_graph(data, query)`, with `data` the data folder (`main` gives the `data/` of the repo,
the tests a temporary one) and `query` the path of the query.

## Steps

1. [GeospatialRegionReader](../../Readers/geospatial_region_reader.md) reads the query.
2. [OsmTranslator](../../GIS/osm_translator.md) translates `data/OSM/<osm_file>` into an empty graph: the
   nodes inside the box, the ways touching them, every relation.
3. Prints `kanto-261203.osm.pbf -> graph: N nodes, N edges, N ways, N relations`.
4. [RegionSaver](../../Savers/region_saver.md) writes the tiles: each tile holds its nodes, their
   `linked_nodes` and every edge touching them, so no connection is lost between the files.

## Rules to know

- **Size:** the `.pbf` is read whole (402 MB for the Kanto: about a minute in Release), but only the box is
  kept. Saving needs about 4 KB of memory per node kept (1 million nodes: 3.9 GB). The basic query keeps
  about 2 km around Tokyo Station.
- **Build in Release** for real files: in Debug, libosmium is many times slower (`cmake --build build --config Release`).
- A tile already in `data/regions/` is replaced.
