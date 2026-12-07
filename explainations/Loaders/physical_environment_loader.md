# physical_environment_loader — loads the area of a physical environment from data/regions

Code: `src/Loaders/physical_environment_loader.hpp/.cpp` · Tests: `tests/Loaders/physical_environment_loader_unit_test.cpp`,
`tests/Loaders/physical_environment_loader_relation_test.cpp` (tiles saved, then the area loaded)

## What it is

`PhysicalEnvironmentLoader(folder, settings).load(min_lat, min_lon, max_lat, max_lon)` gives the
[physical environment](../Structures/physical_environment.md) of an area, every field filled. The
[region loader](region_loader.md) reads the tiles the box touches into a [graph](../Structures/graph.md);
`from_graph` turns that graph into a physical environment cut at the box. The
[environment selector](../GIS/environment_selector.md) then keeps only what the query asks for.
Inherits from [GenericLoader](generic_loader.md). Called by the script
[Graph → physical environment](../scripts/GIS/graph_to_physical_environment.md).

```cpp
const GeospatialRegionSettings region = GeospatialRegionReader("data/query/geospatial_region_basic.json").read();
const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader("data/query/physical_environment_basic.json").read();
PhysicalEnvironment environment = PhysicalEnvironmentLoader("data/regions", region)
                                      .load(settings.min_lat, settings.min_lon, settings.max_lat, settings.max_lon);
```

```mermaid
flowchart LR
  A["Area<br/>(physical environment query)"] --> L["PhysicalEnvironmentLoader::load"]
  J["GeospatialRegionReader<br/>tile size"] --> L
  L --> R["RegionLoader::load<br/>tiles touched + linked nodes"]
  R --> G["Graph"]
  G --> F["from_graph<br/>cut at the area, every field"]
  F --> P["PhysicalEnvironment"]
```

| | |
| --- | --- |
| Input | the area (degrees), the tiles of `data/regions/` |
| Output | a `PhysicalEnvironment`: the area, every field filled |
| Settings | the region folder and the tile size (geospatial region query), given to the constructor |

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `PhysicalEnvironmentLoader(folder, settings)` | region folder, tile size | — (keeps them for `load`) |
| `load` | area: `min_lat`, `min_lon`, `max_lat`, `max_lon` | the physical environment of the area; throws if a tile file cannot be read |
| `from_graph` (static) | `Graph`, area | the nodes inside the area (borders included) and the edges whose two nodes are inside |

## What each field takes from the graph

| Physical environment | Graph |
| --- | --- |
| `Node::id`, `Edge::id` | the ids of the loaded graph |
| `Node::lat`, `lon`, `osm_id`, `tags`, `relations` | `Node::lat`, `lon`, `osm.osm_id`, `osm.tags`, `osm.relations` |
| `Edge::length_m`, `osm_way_id` | `Edge::length_m`, `osm_way_id` |
| `Edge::tags`, `relations` | the tags and relations of its way (`graph.way_of(edge)`); none for an edge of no way |

## Rules to know

- **Cut at the area:** a node on the border is kept; an edge with one node outside is dropped.
- **Ids are those of the loaded graph:** they depend on the tiles read, so they are not the same from one
  load to the next. The OSM ids are.
- **No connection lost between tiles:** an area across a border reads both tiles; and since each tile holds
  its linked nodes, the edges crossing the border are there.
