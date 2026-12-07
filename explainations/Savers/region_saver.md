# region_saver — saves a graph into the tiles of data/regions

Code: `src/Savers/region_saver.hpp/.cpp` · Tests: `tests/Savers/region_saver_unit_test.cpp`,
and with the loader `tests/Loaders/region_loader_relation_test.cpp`

## What it is

`RegionSaver(folder, settings).save(graph)` cuts a [graph](../Structures/graph.md) into the tiles it
covers and writes one JSON file per tile. It returns `true` if every file was written. The tiles follow
the settings of the [geospatial region reader](../Readers/geospatial_region_reader.md)
(`tile_lat_minutes`, `tile_lon_minutes`); the folder is `data/regions` (another one in the tests):

```cpp
const GeospatialRegionSettings settings = GeospatialRegionReader("data/query/geospatial_region_basic.json").read();
const bool ok = RegionSaver("data/regions", settings).save(graph);
```

Inherits from [GenericSaver](generic_saver.md). Read back by the [region loader](../Loaders/region_loader.md).
Called by the script [OSM → Graph](../scripts/GIS/osm_to_graph.md).

```mermaid
flowchart LR
  J["GeospatialRegionReader<br/>tile size"] --> S
  G["Graph"] --> S["RegionSaver"]
  S --> F["data/regions/40x60/<br/>53_139.json, 53_140.json..."]
  S --> R["true / false"]
```

## Tiles

The whole Earth is cut into tiles of `tile_lat_minutes` x `tile_lon_minutes`, always from latitude 0,
longitude 0. The tile holding a point is `<folder>/<lat minutes>x<lon minutes>/<row>_<col>.json`,
with row = floor(lat × 60 / lat minutes) and col = floor(lon × 60 / lon minutes). With 40 x 60 (the
JIS 1st mesh, about 80 km), Tokyo is `40x60/53_139.json`: the JIS mesh code 5339, with 100 added to
the column. South and west of (0, 0), the numbers are negative. A tile starts on its lower edge:
latitude 36.0 is in row 54.

## Where each element goes

| Element | Tile(s) |
| --- | --- |
| node | the tile of its position (`nodes`) |
| linked node | a copy in `linked_nodes` of every other tile holding a node linked to it by an edge |
| edge | the tiles of its two nodes (one tile, or two when it crosses a border) |
| way | every tile holding one of its nodes |
| relation | every tile holding one of its members (node, way, or relation) |

**No connection lost between the files:** an edge crossing a border is written in both tiles, and each tile
gets a copy of the node on the other side, so a tile read alone keeps every edge of its nodes. The
[region loader](../Loaders/region_loader.md) loads each node and each edge once when it reads several tiles.
A way or a relation copied into several tiles keeps every tile readable alone.

```mermaid
flowchart LR
  subgraph A["tile 53_139"]
    a1["node 102"] -->|"edge 102 -> 103"| a2["linked node 103 (copy)"]
  end
  subgraph B["tile 53_140"]
    b2["linked node 102 (copy)"] -->|"edge 102 -> 103 (same)"| b1["node 103"]
  end
``` A relation none of
whose members is in the graph is not saved: it describes nothing of this region.

## File of one tile (shortened: `tags`, `meta`, `relations` are filled in the real files)

```json
{
  "nodes":        [{"osm_id": 101, "lat": 35.68, "lon": 139.76, "tags": {}, "meta": {}, "relations": []}],
  "linked_nodes": [{"osm_id": 103, "lat": 35.70, "lon": 140.10, "tags": {}, "meta": {}, "relations": []}],
  "edges":        [{"source": 101, "target": 102, "length_m": 1100.0, "way": 900}],
  "ways":      [{"osm_id": 900, "tags": {}, "meta": {}, "relations": [], "node_refs": [101, 102, 103]}],
  "relations": [{"osm_id": 7, "tags": {}, "meta": {}, "relations": [], "members": [{"type": "w", "ref": 900, "role": ""}]}]
}
```

`meta` holds `version`, `changeset`, `timestamp`, `uid`, `user`, `visible`; `relations` holds
`{"relation_id", "role"}`. The five lists are always there, empty or not. nlohmann/json writes the keys in
alphabetical order (`edges`, `linked_nodes`, `nodes`, `relations`, `ways`), on one line: an editor formats it
(VS Code: Shift+Alt+F).

## Rules to know

- **Nodes are found by their OSM id**, not by their graph id: graph ids restart at 0 in every graph,
  OSM ids never change. `save` returns `false`, writing nothing, if a node has no OSM id.
- **A tile already in the folder is replaced.** Completing a tile with a second `.pbf` (Kanto then
  Tohoku) is the work of the script OSM → Graph, before saving. A tile written with a box holds only what
  the box held.
- **Memory:** every tile is built in memory before writing, about 4 KB per node (1 million nodes: 3.9 GB).
- If a file cannot be written, `save` returns `false`; the tiles written before stay.
