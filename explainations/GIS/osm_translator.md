# osm_translator — OSM file into the graph

Code: `src/GIS/osm_translator.hpp/.cpp` · Tests: `tests/GIS/osm_translator/` (function, relation, component) · Fixtures: `tests/GIS/osm_translator/fixtures/`

## What it is

The first translator: `OsmTranslator : GenericTranslator<Graph>` (see [generic_translator.md](generic_translator.md)). It reads a `.pbf` OSM file with libosmium and puts what lies in a box
into a [Graph](../Structures/graph.md): the nodes inside the box, the ways touching them (cut into edges), and
every relation, with all their tags and metadata. It classifies nothing. An element whose OSM id is already in
the graph is **updated**, not added again. The script [OSM → Graph](../scripts/GIS/osm_to_graph.md) takes the
file and the box from its query.

```cpp
Graph g;
g = OsmTranslator("data/OSM/kanto.osm.pbf", Box{35.672, 139.757, 35.692, 139.777}).translate(std::move(g));
g = OsmTranslator("data/OSM/kanto_new.osm.pbf").translate(std::move(g)); // no box: the whole file; same ids: updated
```

| | |
| --- | --- |
| Input | a `Graph` (empty, or already filled) |
| Output | the same `Graph`, with the file's elements added or updated |
| Settings | the path of the `.pbf` file and the `Box` (degrees; the whole Earth by default), given to the constructor |

**Why a box:** the translation keeps every node in memory, and saving the tiles needs about 4 KB per node
(measured: 1 million nodes, 3.9 GB). The Kanto has about 50 million nodes: translated whole, it does not fit
in a PC. The box keeps only the nodes asked for; the file is still read once, from start to end.

## What it does to the graph

| Element of the file | Not in the graph yet | Already in the graph (same OSM id) |
| --- | --- | --- |
| node outside the box | skipped | skipped (left as it is) |
| node inside the box | added (new `GeoId`) | position, tags and metadata overwritten; same `GeoId` |
| way with no node in the graph | skipped | — (see next line) |
| way | stored, then cut into edges | tags, metadata and node list overwritten; its old edges are removed, then built again |
| relation | stored | old memberships removed from its old members; tags, metadata and members overwritten |

It never removes a node, a way or a relation, even if the new file no longer has it.

## Flow

The file is sorted: nodes, then ways, then relations. `translate` reads it once:

```mermaid
flowchart TB
  T["translate(graph)"] --> I["index_osm_nodes"]
  I --> N["each node in_box: add_osm_node"]
  N --> W{"each way: already there?"}
  W -- yes --> RW["remove_way_edges"] --> AW
  W -- no --> H{"has_indexed_node?"}
  H -- no --> SK["skipped: outside the box"]
  H -- yes --> AW["add_osm_way, then add_way_edges"]
  AW --> R{"each relation: already there?"}
  R -- yes --> D["detach_memberships"] --> AR
  R -- no --> AR["add_osm_relation"]
  AR --> A["after the read: attach_memberships"]
```

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `in_box` | `Box`, point (lat, lon) | true if the point is inside the box, borders included |
| `has_indexed_node` | OSM way, `NodeIndex` | true if one of the way's nodes is in the index (so in the graph) |
| `to_osm_data` | an OSM element (node, way or relation) | its `OsmData` (id, tags, metadata) |
| `haversine_m` | two points (lat, lon in degrees) | distance in metres |
| `index_osm_nodes` | `Graph` | `NodeIndex` (OSM id → `GeoId`) of the OSM nodes already in it |
| `add_osm_node` | `Graph`, OSM node, `NodeIndex` | the node added, or overwritten if its id is in the index; skipped without location |
| `add_osm_way` | `Graph`, OSM way | the way stored in `graph.ways`, or overwritten (its `osm.relations` kept) |
| `remove_way_edges` | `Graph`, OSM way id, `NodeIndex` | the way's edges removed from the graph (`Graph::remove_edge`, found in the `out_edges` of its nodes), its `edges` emptied |
| `add_way_edges` | `Graph`, OSM way id, `NodeIndex` | new edge ids: both directions of each segment whose nodes are known |
| `add_osm_relation` | `Graph`, OSM relation | the relation stored in `graph.relations`, or overwritten (its `osm.relations` kept) |
| `detach_memberships` | `Graph`, OSM relation id, `NodeIndex` | the relation removed from the `osm.relations` of its current members |
| `attach_memberships` | `Graph`, OSM relation id, `NodeIndex` | the relation added to the `osm.relations` of its members |
| `OsmTranslator(file, box)` | path of the `.pbf` file, `Box` (whole Earth by default) | — (keeps them for `translate`) |
| `OsmTranslator::translate` | `Graph` | the `Graph` with the file's elements added or updated |

## Rules to know

- **Nothing is filtered but the box:** every way touching the box becomes edges. Choosing what an agent may
  use comes later (environment selector).
- **Relations are always kept**, even those with no member in the box: there are few of them, and the
  [region saver](../Savers/region_saver.md) writes only those with a member in a tile.
- **Both directions:** a way of n nodes gives 2 × (n − 1) edges. `oneway` stays a tag of the way.
- **Missing nodes:** a segment with a node not in the file, or outside the box, is skipped; the rest of the way stays.
- **Rebuilt edges get new `GeoId`s:** pointers to the old edges of an updated way are no longer valid.
- **Lengths:** when a node moves, only the edges of the ways in the same file are rebuilt with the new length.
- **Update files:** a file used to update a graph is a whole extract of the same region (a newer one), as
  in [architecture.md](../../architecture.md): every way and relation of a moved or added node is then in the
  file, and is rebuilt. A partial file (only some changed elements) would leave old lengths and links.
- **Order of the file:** the file must be sorted (nodes, then ways, then relations), as Geofabrik extracts
  and `osmium` outputs are; an unsorted file is sorted first with `osmium sort`.
- **Preconditions:** `remove_way_edges`, `add_way_edges`, `detach_memberships` and `attach_memberships`
  throw `std::out_of_range` if the way or relation id is not stored yet.
- **Errors:** `translate` takes the graph by value (moved in); if it throws (file missing or unreadable),
  the input graph is lost: `Graph` can be moved but not copied.

## Needs (other components)

- `Graph::remove_edge(source, edge)` (Structures): erases one edge and its pointer in its source node's `out_edges`.

## Outputs

In memory only: the returned `Graph`.

## Tests

| Level (CTest labels) | Checks |
| --- | --- |
| function (`gis;unit`) | each function alone, on OSM objects built in memory, including the overwrite cases and the box borders |
| relation (`gis;relation`) | `add_osm_node` + `add_way_edges`, `add_osm_way` + `add_way_edges`, `remove_way_edges` + `add_way_edges`, `add_osm_node` / `add_osm_way` / `add_osm_relation` + `attach_memberships`, `detach_memberships` + `attach_memberships` |
| component (`gis;e2e`) | `translate` on `tiny.osm.pbf` (counts, tags, memberships), with three boxes (without node 4, node 4 only, nothing), missing and broken files, existing graph kept, then `tiny_v2.osm.pbf` (a node moved, a tag added, a way with another node list, a relation with another member): updated, nothing doubled |

Run one function's test: `ctest --test-dir build -R osm_translator_unit.add_way_edges` (an unknown name fails);
one level: `main tests gis-unit`, `gis-relation`, `gis-e2e`.

Fixtures: `tiny.osm.pbf` holds 4 nodes, 2 ways (one refers to a node missing from the file) and 2 relations
(one inside the other); `tiny_v2.osm.pbf` is the same file updated. Both are made from their readable `.osm`
with `osmium cat tiny.osm -o tiny.osm.pbf`. `broken.osm.pbf` is the first 80 bytes of a `.pbf`.

## Build

Needs libosmium, protozero, zlib, bzip2 and expat (all in the vcpkg list of the C++ setup guide).
On Windows, `NOMINMAX` is defined for the `gis` library: `<windows.h>`, included by libosmium, would
otherwise turn `min` / `max` into macros.
