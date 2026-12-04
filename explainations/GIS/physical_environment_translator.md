# physical_environment_translator — graph into a physical environment

Code: `src/GIS/physical_environment_translator.hpp/.cpp` · Tests: `tests/GIS/physical_environment_translator/` (unit, relation, e2e) · Test graph: `pe_test_graph.hpp`

## What it is

Builds a [physical environment](../Structures/physical_environment.md) from the area's [graph](../Structures/graph.md),
keeping only what the settings of the [physical environment reader](../Readers/physical_environment_reader.md) ask for.
A class of its own: a [translator](translator.md) turns a graph into a graph; this one turns it into another structure.

```cpp
const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader("data/scripts/environment.json").read();
const PhysicalEnvironment env = PhysicalEnvironmentTranslator(settings).translate(graph);
```

| | |
| --- | --- |
| Input | a `Graph` (not changed) |
| Output | a new `PhysicalEnvironment` |
| Settings | a `PhysicalEnvironmentSettings`, given to the constructor |

## What is kept

As the reader's settings say:

- **Edges:** both nodes inside the area (`min_lat` … `max_lon`, bounds included) and the edge's way has one
  of the tags of `edges`.
- **Nodes:** the nodes of the kept edges, and the nodes inside the area having one of the tags of `nodes`.

## Flow

```mermaid
flowchart TB
  T["translate(graph)"] --> E["each edge (from each node's out_edges): keep_edge?"]
  E -- yes --> C["copy_edge: copy_node for its two nodes, then the edge"]
  T --> N["then each node: keep_node?"]
  N -- yes --> CN["copy_node (nothing if already there)"]
```

A graph edge does not store its source: `translate` goes through each node's `out_edges`, so it knows it.

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `in_area` | graph node, settings | `true` if the node is inside the area |
| `has_tag` | tags, list of `key=value` | `true` if one of the listed tags is in `tags` |
| `select_tags` | tags, list of keys | the tags with these keys; every tag with `{"*"}` |
| `keep_edge` | graph, source node, edge, settings | `true` if the edge is kept |
| `keep_node` | graph node, settings | `true` if the node is kept for its own tags |
| `copy_node` | graph node, settings, environment | the node added with the asked fields; nothing if it is already there |
| `copy_edge` | graph, source node, edge, settings, environment | its two nodes (`copy_node`) and the edge added, with the asked fields taken from its way |
| `PhysicalEnvironmentTranslator(settings)` | settings | — (keeps them for `translate`) |
| `PhysicalEnvironmentTranslator::translate` | graph | the physical environment |

## Rules to know

- **The graph is not changed.**
- **An edge whose way is not in `graph.ways` is never kept:** it has none of the asked tags.
  With `edges: []`, no edge is kept; with `nodes: []`, only the nodes of kept edges are.
- **Ids are those of the graph.**
- **Not done here:** typed values (speed as a number, edge kinds), changes during an episode and
  connectivity checks per agent type, planned in architecture.md.

## Outputs

In memory only: the returned `PhysicalEnvironment`.

## Tests

| Test (labels) | Checks |
| --- | --- |
| `physical_environment_translator_unit_test` (`gis;unit`) | each function alone: bounds of the area, tag matching, tag selection, kept and dropped edges and nodes, fields on and off |
| `physical_environment_translator_relation_test` (`gis;relation`) | `keep_edge` + `copy_edge`, `copy_edge` + `copy_node` (shared node added once), `keep_node` + `copy_node` |
| `physical_environment_translator_e2e_test` (`gis;e2e`) | `translate` with every field, with none, and with other filters; the graph is not changed; the environment stays usable once the graph is gone |

`pe_test_graph.hpp` gives the test graph (6 nodes, 4 ways, one edge of a way not in the graph) and settings asking for every field.
