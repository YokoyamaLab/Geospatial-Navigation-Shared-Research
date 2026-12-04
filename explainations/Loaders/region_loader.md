# region_loader — loads the tiles of data/regions into one graph

Code: `src/Loaders/region_loader.hpp/.cpp` · Tests: `tests/Loaders/region_loader/region_loader_unit_test.cpp`,
`tests/Loaders/region_loader/region_loader_relation_test.cpp` (save then load)

## What it is

`RegionLoader(folder, settings).load(min_lat, min_lon, max_lat, max_lon)` reads every tile file
touched by the box and assembles them into one [graph](../Structures/graph.md). The files and their
names are those of the [region saver](../Savers/region_saver.md), with the same settings of the
[geospatial region reader](../Readers/geospatial_region_reader.md).
Inherits from [GenericLoader](generic_loader.md).

```mermaid
flowchart LR
  A["Box<br/>(from the query)"] --> L["RegionLoader"]
  J["GeospatialRegionReader<br/>tile size"] --> L
  F["data/regions/40x60/<br/>tiles touched by the box"] --> L
  L --> G["Graph"]
```

## How it assembles

1. Reads every tile file touched by the box. A tile with no file holds no data (sea, not built yet).
2. Adds every node. The graph gives them new ids; the OSM id links them to the edges.
3. Adds each way and relation once (a copy is in every tile that needs it; the first one read is kept).
4. Adds each edge whose two nodes are loaded, and lists it in its way. An edge leaving the loaded
   tiles is dropped.

## Rules to know

- **Whole tiles are loaded.** Cutting exactly at the box is the work of the query module.
- **The order of the edges in a way can change** after a save and a load; the edges themselves are the same.
- Throws if a tile file cannot be read.
