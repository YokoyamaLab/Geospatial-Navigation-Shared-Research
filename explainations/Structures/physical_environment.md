# physical_environment — the structure of one experiment

Code: `src/Structures/physical_environment.hpp/.cpp` · Tests: `tests/Structures/physical_environment/physical_environment_unit_test.cpp`, `physical_environment_relation_test.cpp`

## What it is

A lighter graph built from the area's [graph](graph.md), with only the nodes, edges and fields an
experiment asks for (see the [physical environment reader](../Readers/physical_environment_reader.md)).
One class and two structures: `PhysicalEnvironment`, `PhysicalEnvironment::Node`, `PhysicalEnvironment::Edge`
(inside the class, so that they do not clash with the `Node` and `Edge` of the graph).
It is loaded from the tiles by the [physical environment loader](../Loaders/physical_environment_loader.md),
every field filled; its content is then chosen by the [environment selector](../GIS/environment_selector.md),
a translator `PhysicalEnvironment` → `PhysicalEnvironment`, and it is saved in `data/area/` by the
[physical environment saver](../Savers/physical_environment_saver.md).

## Elements

```mermaid
classDiagram
  class PhysicalEnvironment {
    +add_node(id, lat, lon) Node&
    +add_edge(id, source, target) Edge&
    +node(id) Node*
    +edge(id) Edge*
    +node(id) const Node*
    +edge(id) const Edge*
    +nodes() map
    +edges() map
  }
  class Node {
    id : GeoId
    out_edges : const Edge*[]
    lat, lon : double
    osm_id : int64
    tags : map
    relations : OsmMembership[]
    agents : set of AgentId
    tasks : set of TaskId
  }
  class Edge {
    id : GeoId
    target : const Node*
    length_m : double
    osm_way_id : int64
    tags : map
    relations : OsmMembership[]
    agents : set of AgentId
  }
  PhysicalEnvironment *-- Node
  PhysicalEnvironment *-- Edge
  Node --> Edge : out_edges
  Edge --> Node : target
```

Every field exists; a field the settings did not ask for stays empty (`0`, `{}`).
`OsmMembership` and `GeoId` are those of [graph.hpp](graph.md). There is no metadata (`OsmMeta`), and no
table of ways or relations: an edge carries the tags and relations of its way itself.

| Field | Filled when | From the graph |
| --- | --- | --- |
| `Node::lat`, `Node::lon` | `node_position` | `Node::lat`, `Node::lon` |
| `Node::osm_id` | `node_osm_id` | `Node::osm.osm_id` |
| `Node::tags` | `node_tags` | `Node::osm.tags`: the listed keys, or every key with `"*"` |
| `Node::relations` | `node_relations` | `Node::osm.relations` |
| `Edge::length_m` | `edge_length` | `Edge::length_m` |
| `Edge::osm_way_id` | `edge_osm_id` | `Edge::osm_way_id` |
| `Edge::tags` | `edge_tags` | the tags of its way: the listed keys, or every key with `"*"` |
| `Edge::relations` | `edge_relations` | the relations of its way |

Always kept: `id`, `out_edges`, `target` (the links). `node_meta` and `edge_meta` of the settings are not used.

`Node::agents`, `Node::tasks` and `Edge::agents` are not read from the settings: they hold the ids of the
[meta-agents](meta_agent.md) and [tasks](task.md) on that element during an episode. Only the meta-agents that
are not inside another one are listed: a car carrying a user counts once on its edge (its load for BPR). A task
waits on a node, never on an edge. They start empty, and the saver does not write them: the file of `data/area`
stays the static map.

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `add_node` | id, lat, lon | the new node; throws `std::invalid_argument` if the id is taken |
| `add_edge` | id, source id, target id | the new edge, added to the source's `out_edges`; throws `std::out_of_range` if a node is unknown, `std::invalid_argument` if the id is taken |
| `node` / `edge` | id | pointer to the element, or `nullptr`; `const` on a `const` environment, else modifiable (to change `agents` and `tasks`) |
| `nodes` / `edges` | — | every node / edge, sorted by id |

## Example

```cpp
PhysicalEnvironment env;
env.add_node(1, 35.680, 139.760);
env.add_node(2, 35.681, 139.761);
env.add_edge(10, 1, 2).length_m = 150.0;

for (const PhysicalEnvironment::Edge* e : env.node(1)->out_edges) {
    const PhysicalEnvironment::Node* next = e->target;  // direct access, no search
}
```

## Rules to know

- **Ids are those of the graph:** a node or an edge keeps its `GeoId`, so a result can be traced back to
  the graph. They are not contiguous: the environment holds a part of the graph.
- **Pointers stay valid:** `std::map` never moves its elements, and nothing is erased.
- **Not copyable, only movable**, as the graph.
- **The physical environment is the current state of the episode:** besides the map, its nodes and edges
  hold the agents and tasks on them. The links (`out_edges`, `target`) never change after building.

## Outputs

In memory only; the [physical environment saver](../Savers/physical_environment_saver.md) writes it in `data/area/`.

## Tests

| Test (labels) | Checks |
| --- | --- |
| `physical_environment_unit_test` (`structures;unit`) | each function alone: ids given, ids taken, unknown nodes, lookups, agents and tasks on a node, agents on an edge, sorting, not copyable, addresses kept after a move |
| `physical_environment_relation_test` (`structures;relation`) | `add_node` + `add_edge`: nodes and edges added in any order link by pointers |

That a selected environment stays usable once its input is gone is checked by `environment_selector_unit_test`.
