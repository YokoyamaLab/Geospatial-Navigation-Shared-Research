# generic_loader — the generic class of the loaders

Code: `src/Loaders/generic_loader.hpp/.cpp` · Tested through each loader

## What it is

Every loader inherits from `GenericLoader`. The generic class reads one JSON file; each loader turns the JSON
into its structure.

```mermaid
classDiagram
  class GenericLoader {
    #read_json(file) json
  }
  class RegionLoader {
    +load(box) Graph
  }
  class PhysicalEnvironmentLoader {
    +load(area) PhysicalEnvironment
    +from_graph(graph, area)$ PhysicalEnvironment
  }
  GenericLoader <|-- RegionLoader
  GenericLoader <|-- PhysicalEnvironmentLoader
```

Loaders: [region loader](region_loader.md) (tiles of `data/regions/` into a graph),
[physical environment loader](physical_environment_loader.md) (an area of the tiles, through the region loader).

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `read_json` (`protected`) | file | its JSON; throws `file: problem` if it cannot be opened or is not valid JSON |
