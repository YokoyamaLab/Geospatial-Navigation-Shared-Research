# physical_environment_saver — saves a physical environment into data/area

Code: `src/Savers/physical_environment_saver.hpp/.cpp` · Tests: `tests/Savers/physical_environment_saver_unit_test.cpp`,
`tests/Savers/physical_environment_saver_relation_test.cpp` (query read, then saved)

## What it is

`PhysicalEnvironmentSaver(folder, settings).save(environment)` writes a
[physical environment](../Structures/physical_environment.md) into one JSON file, not cut into tiles:
`<folder>/<experiment>_<region>.json`, the two names coming from the
[physical environment query](../Readers/physical_environment_reader.md). It returns `true` if the file was
written. The folder is `data/area` (another one in the tests). Inherits from [GenericSaver](generic_saver.md).
Called by the script [Graph → physical environment](../scripts/GIS/graph_to_physical_environment.md).

```cpp
const PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader("data/query/physical_environment_basic.json").read();
const bool ok = PhysicalEnvironmentSaver("data/area", settings).save(environment);  // data/area/basic_tokyo_station.json
```

```mermaid
flowchart LR
  Q["PhysicalEnvironmentReader<br/>experiment, region, area"] --> S
  E["PhysicalEnvironment<br/>(after the selector)"] --> S["PhysicalEnvironmentSaver"]
  S --> F["data/area/<br/>basic_tokyo_station.json"]
  S --> R["true / false"]
```

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `PhysicalEnvironmentSaver(folder, settings)` | area folder, the query's settings | — (keeps them for `file` and `save`) |
| `file` | — | `<folder>/<experiment>_<region>.json` |
| `save` | `PhysicalEnvironment` | `true` if the file was written (a file already there is replaced), else `false` |

## File

```json
{
  "area":  {"experiment": "basic", "region": "tokyo_station",
            "min_lat": 35.676, "min_lon": 139.761, "max_lat": 35.688, "max_lon": 139.773},
  "edges": [{"id": 25, "source": 7, "target": 8621, "length_m": 10.8, "osm_way_id": 26692016,
             "tags": {"highway": "primary_link", "maxspeed": "30"}, "relations": []}],
  "nodes": [{"id": 7, "lat": 35.6801, "lon": 139.7623, "osm_id": 25291581, "tags": {}, "relations": []}]
}
```

- **Header first:** `area` says which experiment, which place and which box the file holds. nlohmann/json
  writes the keys in alphabetical order, so `area` comes first, then `edges`, then `nodes`, on one line
  (VS Code formats it: Shift+Alt+F).
- **Every field is there**, as in the structure: a field the query did not ask for is `0`, `{}` or `[]`.
- An edge carries its `source`: the structure keeps it only as the node whose `out_edges` hold the edge.
- `relations` holds `{"relation_id", "role"}`.

## Rules to know

- **One file per experiment and place:** saving again with the same names replaces the file.
- If the file cannot be written, `save` returns `false`.
