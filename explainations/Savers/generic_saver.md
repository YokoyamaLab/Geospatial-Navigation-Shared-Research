# generic_saver — the generic class of the savers

Code: `src/Savers/generic_saver.hpp/.cpp` · Tested through each saver

## What it is

Every saver inherits from `GenericSaver`. The generic class writes one JSON file and says whether it worked;
each saver builds its JSON and chooses its files.

```mermaid
classDiagram
  class GenericSaver {
    #write_json(file, json) bool
  }
  class RegionSaver {
    +save(Graph) bool
  }
  class PhysicalEnvironmentSaver {
    +file() path
    +save(PhysicalEnvironment) bool
  }
  GenericSaver <|-- RegionSaver
  GenericSaver <|-- PhysicalEnvironmentSaver
```

Savers: [region saver](region_saver.md) (tiles of `data/regions/`),
[physical environment saver](physical_environment_saver.md) (one file of `data/area/`).

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `write_json` (`protected`) | file, JSON | `true` if everything was written; creates the folders; a JSON that cannot be written as text leaves no file |
