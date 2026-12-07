# graph_to_physical_environment — script Graph → physical environment of data/area

Code: `scripts/GIS/graph_to_physical_environment.hpp/.cpp` · Tests: `tests/scripts/GIS/graph_to_physical_environment_e2e_test.cpp`
· Queries: `data/query/geospatial_region_basic.json`, `data/query/physical_environment_basic.json`

## What it is

The second line of the GIS: from the tiles written by [OSM → Graph](osm_to_graph.md), it builds the
[physical environment](../../Structures/physical_environment.md) of one experiment and saves it as one JSON file
in `data/area/`.

```
main processing graph-to-pe geospatial_region_basic.json physical_environment_basic.json
```

```mermaid
flowchart LR
  QR["data/query/<br/>geospatial_region_basic.json"] --> GR["GeospatialRegionReader<br/>tile size"]
  QE["data/query/<br/>physical_environment_basic.json"] --> PR["PhysicalEnvironmentReader<br/>names, area, what to take"]
  T["data/regions/40x60/<br/>tiles"] --> L["PhysicalEnvironmentLoader<br/>area, every field"]
  GR --> L
  PR --> L
  L --> S["EnvironmentSelector<br/>what is asked, largest connected component"]
  PR --> S
  S --> V["PhysicalEnvironmentSaver"]
  PR --> V
  V --> F["data/area/<br/>basic_tokyo_station.json"]
```

| | |
| --- | --- |
| Input | the two queries (file names in `data/query/`), the tiles of `data/regions/` |
| Output | `data/area/<experiment>_<region>.json`, and a summary printed |
| Returns | `true` if the file was written; throws if a query or a tile cannot be read |

Function: `graph_to_physical_environment(data, region_query, environment_query)`, with `data` the data folder
(`main` gives the `data/` of the repo, the tests a temporary one).

## Steps

1. The [geospatial region reader](../../Readers/geospatial_region_reader.md) gives the tile size; the
   [physical environment reader](../../Readers/physical_environment_reader.md) gives the names, the area and
   what to take.
2. [PhysicalEnvironmentLoader](../../Loaders/physical_environment_loader.md) loads the area from the tiles,
   every field filled. Prints `area loaded: N nodes, N edges`.
3. [EnvironmentSelector](../../GIS/environment_selector.md) keeps the edges and nodes asked, then the largest
   connected component, with the fields asked. Prints `kept: N nodes, N edges`.
4. [PhysicalEnvironmentSaver](../../Savers/physical_environment_saver.md) writes the file. Prints where.

## Rules to know

- **The area must lie inside the box of the geospatial region query:** outside it, the tiles hold nothing and
  the environment is cut or empty (the summary shows it).
- **The same names replace the file:** change `experiment` or `region` to keep both.
- Checked on real OSM data (Helsinki): the same environment with one tile or with nine small tiles, and it is
  one connected piece.
