# physical_environment_reader — query of a physical environment

Code: `src/Readers/physical_environment_reader.hpp/.cpp` · Tests: `tests/Readers/physical_environment_reader_unit_test.cpp`

## What it is

A physical environment is an area. It is built from the tiles of `data/regions/` and saved as JSON
in `data/area/`. This reader reads its query (in `data/query/`): its name, the area, which edges and
nodes to keep, and which data of the [graph](../Structures/graph.md) they carry. Inherits from
[GenericReader](generic_reader.md). The script [Graph → physical environment](../scripts/GIS/graph_to_physical_environment.md)
runs the whole line:

```mermaid
flowchart LR
  R["PhysicalEnvironmentReader<br/>the query: name, area, what to take"] --> L["PhysicalEnvironmentLoader<br/>area from data/regions/"]
  L --> S["EnvironmentSelector<br/>P.E. in, P.E. out"]
  R --> S
  S --> V["PhysicalEnvironmentSaver<br/>data/area/experiment_region.json"]
  R --> V
```

The [physical environment loader](../Loaders/physical_environment_loader.md) loads the area of the query
from the tiles of `data/regions/`, every field filled. The [environment selector](../GIS/environment_selector.md),
a translator (physical environment in, physical environment out), keeps only what is asked, then its largest
connected component. The [physical environment saver](../Savers/physical_environment_saver.md) writes it in
`data/area/<experiment>_<region>.json`.

## JSON

```json
{
  "script": "physical_environment",
  "version": 1,
  "experiment": "basic",
  "region": "tokyo",
  "min_lat": 35.52,
  "min_lon": 139.56,
  "max_lat": 35.82,
  "max_lon": 139.92,
  "edges": ["highway=motorway", "highway=motorway_link", "highway=primary", "highway=residential",
            "highway=footway", "railway=rail", "railway=subway"],
  "nodes": ["amenity=parking", "amenity=bicycle_parking"],
  "edge_length": true,
  "edge_osm_id": false,
  "edge_tags": ["maxspeed", "oneway", "width", "incline"],
  "edge_meta": false,
  "edge_relations": false,
  "node_position": true,
  "node_osm_id": false,
  "node_tags": ["name"],
  "node_meta": false,
  "node_relations": false
}
```

The area above is roughly Tokyo's 23 wards. Every key is required. A smaller example, around Tokyo
Station: `data/query/physical_environment_basic.json`.

## Each key and what it takes from the graph

An edge has no OSM data of its own: its tags, metadata and relations are those of its way,
`ways[edge.osm_way_id]` in the graph.

| Key | Type | Takes from the `Graph` |
| --- | --- | --- |
| `experiment`, `region` | text: letters, digits, `_`, `-` | nothing: they name the file, `data/area/<experiment>_<region>.json` |
| `min_lat`, `max_lat` | number in [-90, 90], min < max | the area |
| `min_lon`, `max_lon` | number in [-180, 180], min < max | the area |
| `edges` | list of tags `key=value` | keeps the edges whose way has one of these tags |
| `nodes` | list of tags `key=value` | keeps the nodes having one of these tags (the nodes of kept edges are always kept); only the largest connected component stays, so a node linked to no kept edge is dropped |
| `edge_length` | true / false | `Edge::length_m` |
| `edge_osm_id` | true / false | `Edge::osm_way_id` |
| `edge_tags` | list of tag keys, or `["*"]` | the way's tags: these keys only, or every key |
| `edge_meta` | true / false | the way's `OsmMeta` (version, changeset, timestamp, uid, user, visible): no effect yet, the physical environment has no meta field |
| `edge_relations` | true / false | the way's relations (id + role) |
| `node_position` | true / false | `Node::lat`, `Node::lon` |
| `node_osm_id` | true / false | `Node::osm.osm_id` |
| `node_tags` | list of tag keys, or `["*"]` | `Node::osm.tags`: these keys only, or every key |
| `node_meta` | true / false | `Node::osm.meta`: no effect yet, the physical environment has no meta field |
| `node_relations` | true / false | `Node::osm.relations` (id + role) |

Always kept, so not in the JSON: the links that make the graph (ids, `Edge::target`, `Node::out_edges`).

Rules: a tag in `edges` or `nodes` is written `key=value`; a tag key holds no `=`; `"*"` must be
alone in its list; `[]` means none.

## Output

`PhysicalEnvironmentReader(file).read()` returns a `PhysicalEnvironmentSettings` (same fields), in memory.
