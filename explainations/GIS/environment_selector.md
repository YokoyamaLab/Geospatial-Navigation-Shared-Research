# environment_selector — keeps in a physical environment only what is asked

Code: `src/GIS/environment_selector.hpp/.cpp` · Tests: `tests/GIS/environment_selector/`
(`environment_selector_unit_test.cpp`, `environment_selector_relation_test.cpp` with the reader;
test environment: `full_environment.hpp`)

## What it is

A [translator](generic_translator.md) of [physical environments](../Structures/physical_environment.md):
`EnvironmentSelector : GenericTranslator<PhysicalEnvironment>`. It takes the physical environment of the
area, with every field filled, and returns a new one holding only what the query of the
[physical environment reader](../Readers/physical_environment_reader.md) asks for, as one connected piece.

```cpp
const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader("data/query/physical_environment_basic.json").read();
environment = EnvironmentSelector(settings).translate(std::move(environment));
```

```mermaid
flowchart LR
  R["PhysicalEnvironmentReader<br/>the query: area, what to take"] --> L["PhysicalEnvironmentLoader<br/>the area, every field"]
  L --> S["EnvironmentSelector<br/>P.E. in, P.E. out"]
  R --> S
  S --> V["PhysicalEnvironmentSaver<br/>one JSON in data/area"]
```

| | |
| --- | --- |
| Input | a `PhysicalEnvironment`: the area, every field filled (from the [physical environment loader](../Loaders/physical_environment_loader.md)) |
| Output | a new `PhysicalEnvironment`, same ids |
| Settings | a `PhysicalEnvironmentSettings`, given to the constructor |

## What is kept

- **Edges:** those whose tags have one of the tags of `edges` (written `key=value`). In a physical
  environment, the tags of an edge are those of its OSM way.
- **Nodes:** the two nodes of each kept edge, and the nodes whose tags have one of the tags of `nodes`.
- **Largest connected component:** of all these edges and nodes, only the largest connected piece stays
  (the one with the most nodes; on a tie, the one holding the smallest id). Directions are ignored: an OSM
  way gives both directions of each segment anyway, so the piece kept is also strongly connected. A node kept
  for its tag but linked to no kept edge (e.g. a parking beside the road) is dropped.
- **Fields:** only those asked for; the others stay empty (`0`, `{}`).

| Field | Kept when |
| --- | --- |
| `Node::lat`, `Node::lon` | `node_position` |
| `Node::osm_id` | `node_osm_id` |
| `Node::tags` | always: the keys of `node_tags`, or every key with `["*"]` |
| `Node::relations` | `node_relations` |
| `Edge::length_m` | `edge_length` |
| `Edge::osm_way_id` | `edge_osm_id` |
| `Edge::tags` | always: the keys of `edge_tags`, or every key with `["*"]` |
| `Edge::relations` | `edge_relations` |

Always kept: ids, `out_edges`, `target` (the links).

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `EnvironmentSelector(settings)` | the settings | — (keeps them for `translate`) |
| `translate(environment)` | a physical environment | the new one, holding only what is asked |

Inside (`private`, tested through `translate`): `has_tag`, `largest_component`, `select_tags`, `copy_node`,
`copy_edge`.

```mermaid
flowchart LR
  T["translate(environment)"] --> C["largest_component<br/>edges and nodes asked (has_tag),<br/>directions ignored"]
  C --> E["edges asked in it: copy_node x2, copy_edge"]
  E --> N["nodes asked in it: copy_node"]
  N --> O["new environment, fields asked only (select_tags)"]
```

## Rules to know

- **Ids stay the same**, and the links of the new environment point inside it: it stays usable once
  the input is gone.
- **The input must hold every field**: an edge whose tags were already removed cannot match `edges`.
- **The area is not cut here**: the input is already the area (cut by the loader).
- **Not done yet:** `node_meta` and `edge_meta` have no effect, since `PhysicalEnvironment` has no
  metadata field.
