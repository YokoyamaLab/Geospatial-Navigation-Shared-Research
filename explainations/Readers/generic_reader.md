# generic_reader — the generic class of the readers

Code: `src/Readers/generic_reader.hpp/.cpp` · Tests: `tests/Readers/generic_reader_unit_test.cpp`

## What it is

Every reader inherits from `GenericReader`. The generic class opens one query (a settings JSON of
`data/query/`) and gives its values with the type asked, through one function, `get<T>`. Each reader lists
its keys and adds its own rules (ranges, formats). The JSON holds parameters only, no logic. Every error says `file: key: problem`,
e.g. `environment.json: max_lat: must be greater than min_lat`.

## How it fits

```mermaid
classDiagram
  class GenericReader {
    #GenericReader(file, script, version)
    #get~T~(key)
    #fail(key, problem)
    #check_box(min_lat, min_lon, max_lat, max_lon)
  }
  class GeospatialRegionReader {
    +read() GeospatialRegionSettings
  }
  class PhysicalEnvironmentReader {
    +read() PhysicalEnvironmentSettings
    -get_name(key)
    -get_tags(key)
    -get_tag_keys(key)
  }
  GenericReader <|-- GeospatialRegionReader
  GenericReader <|-- PhysicalEnvironmentReader
```

Readers: [geospatial region](geospatial_region_reader.md), [physical environment](physical_environment_reader.md).
Use: `PhysicalEnvironmentSettings settings = PhysicalEnvironmentReader(file).read();`

## Functions

All are `protected`: only the readers use them. The generic class holds only what the readers use.

| Function | Input | Output |
| --- | --- | --- |
| `GenericReader(file, script, version)` | JSON file, expected `"script"` and `"version"` | throws if the file cannot be opened, is not valid JSON, or has another script or version |
| `get<T>` | key | the value as a `T`: `double`, `bool`, `std::string`, `std::vector<std::string>`… |
| `fail` | key, problem | throws `file: key: problem`; for the rules of one reader |
| `check_box` | `min_lat`, `min_lon`, `max_lat`, `max_lon` | throws if the box leaves the Earth ([-90, 90], [-180, 180]) or is empty (needs min < max); used by both readers |

`get<T>` throws if the key is missing or holds another type (e.g. `true` read as a `double`):
nlohmann/json checks the type.
Read numbers as `double`: asked for an `int`, nlohmann/json turns `1.5` into `1` without error.

## Rules to know

- **Every JSON has `"script"` and `"version"`**: the file of one reader given to another is refused.
  Raise `"version"` when the format of a script's JSON changes.
- **Every key is required**: no default value is hidden in the code. An empty list `[]` says "none".
- **A key with a typo is caught as missing**, since every key is required. A key that no reader
  reads is ignored: when the format of a JSON changes, raise its `"version"` so old files are refused.
- **Strict JSON**: no comments, no trailing comma.
- The first error stops the reading.

## Add a reader

1. `src/Readers/<name>_reader.hpp/.cpp`: one struct with the settings, and one class that inherits
   from `GenericReader`, with a constructor (script name, version) and `read()`, which calls
   `get<T>` for each key and checks its own rules with `fail`.
   Add the `.cpp` to `add_library(readers ...)` in `CMakeLists.txt`.
2. `tests/Readers/<name>_reader_unit_test.cpp`, and its block in `CMakeLists.txt`
   (labels `readers;unit`).
3. `explainations/Readers/<name>_reader.md`, with an example JSON.

## Outputs

In memory only. The real queries are in `data/query/`; the tests write their own files in the
temporary folder of the system.
