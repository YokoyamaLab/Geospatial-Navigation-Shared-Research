# graph — directed graph of the OSM data

Code: `src/Structures/graph.hpp/.cpp` · Tests: `tests/Structures/graph/graph_unit_test.cpp`, `graph_relation_test.cpp`

## What it is

A directed graph that algorithms can walk directly. Every OSM datum of each element stays
reachable from it. It replaces `MyData` from ConflictualMAS.

## Elements

```mermaid
classDiagram
  class Node {
    id : GeoId
    out_edges : Edge* list
    lat, lon
    osm : OsmData
  }
  class Edge {
    id : GeoId
    target : Node*
    length_m
    osm_way_id
  }
  class OsmWay {
    osm : OsmData
    node_refs : OSM node ids
    edges : GeoId list
  }
  class OsmRelation {
    osm : OsmData
    members : type, ref, role
  }
  class OsmData {
    osm_id
    tags : key = value
    meta : version, changeset, timestamp, uid, user, visible
    relations : relation id + role
  }
  Node --> Edge : out_edges
  Edge --> Node : target
  Edge ..> OsmWay : osm_way_id
  Node *-- OsmData
  OsmWay *-- OsmData
  OsmRelation *-- OsmData
```

| Element | Holds |
| --- | --- |
| `Node` | its id, pointers to its outgoing edges, its exact lat/lon, its OSM data |
| `Edge` | its id, a pointer to its target (this gives the direction), its length, the id of its OSM way |
| `OsmWay` | one OSM way (e.g. a whole street), stored once and shared by all its edges |
| `OsmRelation` | one OSM relation (bus line, turn restriction, ...) and its members with their role |
| `OsmData` | everything OSM says about one element: id, tags, metadata, relations it belongs to |

An edge is one segment of a way, in one direction: a way of n nodes gives 2 × (n − 1) edges
(when all its nodes are in the file).

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `add_node` | lat, lon, OSM data | id of the new node |
| `add_edge` | source id, target id, length, OSM way id | id of the new edge (added to the source's `out_edges`); throws if a node is unknown |
| `remove_edge` | source id, edge id | the edge erased, and removed from the source's `out_edges`; throws if it is not an out edge of the source. `OsmWay::edges` is not changed: the caller keeps it up to date |
| `node` / `edge` | id | pointer to the element, or `nullptr` |
| `way_of` | edge id | its OSM way, or `nullptr` |
| `nodes` / `edges` | — | every node / edge, sorted by id |

## Example

```cpp
Graph g;
GeoId a = g.add_node(35.680, 139.760);
GeoId b = g.add_node(35.681, 139.761);
g.add_edge(a, b, 150.0);

for (const Edge* e : g.node(a)->out_edges) {
    const Node* next = e->target;  // direct access, no search
}
```

## Rules to know

- **Ids** (`GeoId`, a 64-bit integer) are given by the graph when an element is added: 0, 1, 2...
  Nodes and edges each have their own counter. The OSM id stays in `osm.osm_id`.
- **Links are pointers** (`out_edges`, `target`): one step node → edge → node is a direct access.
  Each element carries its own id (`edge->id`, `edge->target->id`).
- **Pointers stay valid**: `std::map` never moves its elements. Only `remove_edge` erases: the pointers to
  that edge are no longer valid, every other pointer stays valid. Nodes are never erased.
- **Not copyable, only movable**: a copy would point into the original. Pass a graph with
  `std::move(g)`.
- **`length_m`** is not in OSM: the translator computes it once from the two nodes.

## Outputs

In memory. Saved as tiles in `data/regions/` by the [region saver](../Savers/region_saver.md), and
read back by the [region loader](../Loaders/region_loader.md): the graph gives new ids at loading,
the OSM ids stay the same.
