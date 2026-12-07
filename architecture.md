# System Architecture (UML) — GIS focus (OSM)

## Commands (Windows)

In a console of the root of the repo, `C:\Geospatial-Navigation-Shared-Research`:

```bat
:: 1. x64 compiler, in every new console (or open "x64 Native Tools Command Prompt for VS")
"C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvarsall.bat" x64

:: 2. Libraries, once
C:\libs\vcpkg\vcpkg install nlohmann-json:x64-windows libosmium:x64-windows

:: 3. Configure, once (again after adding a file to CMakeLists.txt)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVCPKG_TARGET_TRIPLET=x64-windows -DCMAKE_TOOLCHAIN_FILE=C:/libs/vcpkg/scripts/buildsystems/vcpkg.cmake

:: 4. Build, after every change of the code
cmake --build build

:: 5. Tests
build\main.exe tests all
python tests\scripts\visualization\draw_environment_test.py

:: 6. OSM -> Graph -> physical environment (each asks the number of a query of data\query\...)
build\main.exe processing osm-to-graph
build\main.exe processing graph-to-pe

:: 7. Image 2D of a physical environment of data\area (asks its number), once: pip install matplotlib
python scripts\visualization\draw_environment.py
```

| Step | Writes |
| --- | --- |
| `osm-to-graph` | `data\regions\40x60\<row>_<col>.json` (Tokyo: `53_139.json`) |
| `graph-to-pe` | `data\area\<experiment>_<region>.json` (basic query: `basic_tokyo_station.json`) |
| `draw_environment.py` | the PNG next to the JSON chosen, e.g. `data\area\basic_tokyo_station.png` |

If CMake shows `Hostx86\x86\cl.exe` (a 32-bit console) or does not find `nlohmann_json`: run step 1, delete the
`build` folder (`rmdir /s /q build`), then step 3 again. On Linux or macOS: steps 3 and 4 without
`-DVCPKG_TARGET_TRIPLET` and the toolchain (or with your own), then `./build/main ...`.
Release is needed for the real `.pbf` files: libosmium is many times slower in Debug.

> **Using these diagrams elsewhere.** Every diagram below is plain [Mermaid](https://mermaid.js.org) code.
> - **GitHub / GitLab**: this file sits at the root of the repo; the ```` ```mermaid ```` blocks render automatically.
> - **Mermaid Live Editor** ([mermaid.live](https://mermaid.live)): paste one block to edit it visually and export PNG/SVG.
> - **draw.io / diagrams.net**: *Arrange > Insert > Advanced > Mermaid*, then paste a block.
> - **VS Code**: the *Markdown Preview Mermaid Support* extension previews this file.

## In one minute

The system has five parts. Each has one job and one language:

| Part | Folder | Language | Job |
| --- | --- | --- | --- |
| Structures | `src/Structures` | C++ | The data structures every part shares. Today: the directed graph that holds all OSM data. |
| GIS | `src/GIS` | C++ | Downloads the map data of a region (e.g. Kanto), translates it into a graph, saves it as tiles, and builds the physical environment an experiment needs (e.g. Tokyo). |
| Simulation | `src/Simulation` | C++ | Plays the physical world: agents move, tasks appear, roads get congested. |
| Event stream | — | Java, with Apache Flink | Keeps the simulation's clock: holds every event in time order and tells the C++ which step to execute next. |
| Methods | `src/Methods` | C++ or Python | The research (ALMAA, DMAS, …): see what happens and decide what the agents do. |

The parts talk through small, fixed contracts, so any part can be replaced without touching the others.

Words used in this doc:

- **Graph**: the directed graph of `src/Structures`: nodes, edges and every OSM datum (tags, metadata, ways, relations). See [explainations/Structures/graph.md](explainations/Structures/graph.md).
- **Region**: OSM data (e.g. Kanto, then Tohoku) translated into a graph, every OSM datum kept, and saved as tiles of one grid covering the whole Earth: `data/regions/40x60/53_139.json` (40 x 60 minutes = JIS 1st mesh; Tokyo is tile 53_139). See [explainations/Savers/region_saver.md](explainations/Savers/region_saver.md).
- **Physical environment (area)**: what one experiment starts from (e.g. Tokyo): the area cut out of the region tiles, with only the edges, nodes and data asked in its settings JSON. Built once by the environment selector and saved as JSON in `data/area/`; that file never changes. During an episode the physical environment is the truth: it changes at every step (added or closed edges, congestion, agent positions). Only the simulation writes it; methods read it.
- **Overlay**: how the physical environment stores the changes of one episode, on top of its saved file.
- **Episode**: one complete run, fixed in advance by (city, scenario, seed) and replayed identically for every method.
- **Step**: the unit of simulated time. Every event carries the step at which it happens.
- **OE (operable environment)**: the part of the map one agent type can use. Each method computes its own.
- **Port and adapter**: an interface (port) and one implementation of it (adapter), e.g. `DataSource` and `OsmSource`.

## Repository layout

```
architecture.md        this file: explains the whole project
CMakeLists.txt         builds the code, main and the tests
main.cpp               entry point: launches tests, data processing and simulations
scripts/               the data processing lines run by main, and choose_file (a query chosen by its number)
  GIS/                 osm_to_graph (OSM -> Graph -> tiles), graph_to_physical_environment (tiles -> data/area)
  visualization/       draw_environment.py: a physical environment of data/area, chosen by its number, as a PNG
data/                  data used or produced, by type
  OSM/                 source extracts, e.g. kanto-261203.osm.pbf
  query/               queries of the scripts (settings JSON), one folder per script
    osmtograph/        queries of OSM -> Graph, e.g. geospatial_region_basic.json
    graphtope/         queries of Graph -> physical environment, e.g. physical_environment_basic.json
  regions/             the region as graph tiles, e.g. 40x60/53_139.json (written by RegionSaver)
  area/                the physical environments built for the experiments, e.g. basic_tokyo_station.json
src/                   code, one folder per module
  Structures/          graph.hpp/.cpp, physical_environment.hpp/.cpp
  Readers/             generic_reader, and one reader per kind of script that inherits from it
  Savers/              generic_saver, and one saver per structure that inherits from it
  Loaders/             generic_loader, and one loader per structure that inherits from it
  GIS/                 generic_translator.hpp, osm_translator, environment_selector
  Simulation/
  Methods/
  EventLogsMetricsAnalytics/
tests/                 same module folders as src/
  test_support.hpp     CHECK macros shared by every test
  Structures/          graph/ and physical_environment/: unit and relation tests
  GIS/                 osm_translator/ (with fixtures/), generic_translator/, environment_selector/
  Readers/             one test file per reader, and write_json.hpp
  Savers/              one test file per saver, and region_test_graph.hpp (graph shared with the loader tests)
  Loaders/             one test file per loader, and the relation tests save then load
  scripts/             choose_file unit test; GIS/: one e2e test per script, on a test data folder
  scripts/visualization/  Python test of draw_environment.py (outside CTest)
explainations/         same module folders as src/: one .md per component
  diagrams/            diagram sources (.mmd) and images
  Structures/          graph.md, physical_environment.md
  GIS/                 generic_translator.md, osm_translator.md, environment_selector.md
  Readers/             generic_reader.md, one .md per reader
  Savers/              generic_saver.md, one .md per saver
  Loaders/             generic_loader.md, one .md per loader
  scripts/             choose_file.md; GIS/: one .md per script; visualization/: draw_environment.md
```

| Module | Role |
| --- | --- |
| `Structures` | Data structures shared by every module. Today: the graph and the physical environment. |
| `Readers` | Read the queries of the scripts (`data/query/osmtograph/`, `data/query/graphtope/`): one reader per kind of query. |
| `Savers` | Write a structure into `data/` and say `true` or `false`: one saver per structure. |
| `Loaders` | Read a structure back from `data/`: one loader per structure. |
| `GIS` | Retrieval and translation of geospatial data: every translator inherits from `GenericTranslator`. |
| `scripts` | The data processing lines (`scripts/GIS`): each reads its queries and chains readers, translators, loaders and savers. Run by `main processing`. |
| `Simulation` | The physical world during an episode. |
| `Methods` | The research methods (ALMAA, DMAS, …). |
| `EventLogsMetricsAnalytics` | Event logs, metrics and analytics of the runs. |

Rules for every module:

- Its code, tests and explanations sit in folders of the same name under `src/`, `tests/` and `explainations/`.
- Before writing a function, fix its inputs and outputs. A one-line comment above it says what it does and what it returns.
- Tests: a unit test for every function, a relation test for every pair of functions working together, end-to-end tests for every module, and system tests for the whole project.
- Tests carry the CTest labels `<module>;<level>` (levels: `unit`, `relation`, `e2e`), so the tests of one module run on their own, e.g. on that module's branch.
- The code stays as simple as possible.

## Build, run and test

Needs CMake 3.20 or later, a C++20 compiler, nlohmann/json and libosmium: the commands are at the
[top of this file](#commands-windows).

`main` is the entry point of the project:

| Command | Does |
| --- | --- |
| `main` | Shows the menu, then asks `<category> <action>` |
| `main help` | Shows the menu only |
| `main tests all` | Runs every test |
| `main tests structures` | Runs every test of `Structures` |
| `main tests structures-unit`, `main tests structures-relation` | Runs one level only |
| `main tests readers`, `main tests savers`, `main tests loaders`, `main tests scripts` | Runs every test of one module |
| `main processing osm-to-graph` | Script OSM → Graph: asks a query of `data/query/osmtograph/`, then puts the box of its `.pbf` into the tiles of `data/regions/` ([osm_to_graph.md](explainations/scripts/GIS/osm_to_graph.md)) |
| `main processing graph-to-pe` | Script Graph → physical environment: asks a query of `data/query/graphtope/`, then the query of `data/query/osmtograph/` that made the tiles, then writes the area into `data/area/<experiment>_<region>.json` ([graph_to_physical_environment.md](explainations/scripts/GIS/graph_to_physical_environment.md)) |
| `main simulation …` | Nothing yet |
| `python scripts/visualization/draw_environment.py` | Asks a physical environment of `data/area/` and draws it in 2D, next to its JSON ([draw_environment.md](explainations/scripts/visualization/draw_environment.md)); needs `pip install matplotlib` |

A query is chosen by its number among the files of its folder ([choose_file.md](explainations/scripts/choose_file.md)): to add
one, put a JSON in `data/query/osmtograph/` or `data/query/graphtope/`. `main` finds `data/` by itself (its path is
set by CMake), from any folder.

- **Add an action:** one line in `print_menu()` and one `if` in the function of its category (`tests`, `processing` or `simulation`) in `main.cpp`.
- **Add a test file:** one block in `CMakeLists.txt` (`add_executable`, `target_link_libraries`, `add_test`, labels).
- **Run CTest directly:** `ctest --test-dir build -L structures` (with a Visual Studio build folder, add `-C Release` or `-C Debug`).

## Status

| Part | State |
| --- | --- |
| `Structures`: graph, physical environment | Built and tested (unit and relation tests) |
| `Readers`: generic reader, geospatial region reader, physical environment reader | Built and tested (unit tests) |
| `Savers`: generic saver, region saver, physical environment saver | Built and tested (unit and relation tests) |
| `Loaders`: generic loader, region loader, physical environment loader | Built and tested (unit tests, and save-then-load relation tests) |
| `main.cpp` | Built: runs the tests and the two GIS scripts; simulation actions come with their module |
| GIS: translators | Built: `GenericTranslator<Structure>`; `OsmTranslator` (graph → graph, with a box; unit, relation and e2e tests); `EnvironmentSelector` (physical environment → physical environment, largest connected component; unit and relation tests) |
| `scripts/GIS`: OSM → Graph, Graph → physical environment | Built and tested (e2e tests), checked on real OSM data |
| GIS: retrieval | Planned |
| Whole Kanto at once | Not possible yet: saving needs about 4 KB of memory per node (50 million nodes); a box is translated instead |
| Simulation, event stream, methods | Planned, as described below |

## Principle

The whole system follows a **ports and adapters** architecture. The core defines interfaces (ports). Each data source and each method plugs in through an adapter. Adding a source or a method means writing an adapter, without touching anything else.

The GIS has four steps:

| Step | Role | Port (interface) | First adapter |
| --- | --- | --- | --- |
| Retrieval | Download the source data of a region (e.g. Kanto) | `DataSource` | `OsmSource`: Geofabrik `.osm.pbf` extract |
| Translation | Take a structure, return it processed | `GenericTranslator<Structure>` | `OsmTranslator`: adds the OSM nodes of a box, the ways touching them and every relation to a `Graph`; `EnvironmentSelector`: keeps in a `PhysicalEnvironment` only what is asked, as one connected piece |
| Storage | Save the region as tiles, load the tiles an area touches | `GenericSaver`, `GenericLoader` | `RegionSaver`, `RegionLoader`: JSON tiles in `data/regions/`, each with its linked nodes (built) |
| Physical environment | Load the area as a physical environment, keep what is asked, save it | Readers, loaders, translators, savers | Physical environment reader, loader, environment selector and saver (built), chained by the script Graph → physical environment |

There are **two translation levels**. In the GIS: source data → the `Graph`. Inside each method: the method may translate what it reads into its own structure (OEs and cost matrix for ALMAA, POI graph for DMAS); that stays inside the method. The GIS knows neither the simulation nor the methods.

### What we keep from the ConflictualMAS repo

We keep these ideas, rewritten cleanly:

- Reading `.pbf` files with libosmium, which becomes `OsmSource` + `OsmTranslator`.
- The JSON graph cache (`GeoBoxManager`), which becomes `RegionSaver` and `RegionLoader`: regions stay in JSON, cut into tiles.
- Path searches (incremental Dijkstra, time-dependent A* with BPR), which become small helpers on the graph and the simulation's cost functions.
- Episodes generated in advance and replayed for every method (`EventStream.hpp`, `Episode.hpp`), which become the episode file replayed by Flink.

We redo:

- `MyHandler` (`Box.hpp`) reads, filters and builds the graph all at once. We split it into source, translator, saver and loader.
- `MyData` keeps no tags (road type, `maxspeed`, `oneway`) and its graph is undirected. The `is_valid_way_type` filter keeps only `highway`: no railways. The per-agent-type OEs from the slides cannot be derived from it. It is replaced by the `Graph` of `src/Structures`: directed, with every OSM datum, railways included.
- The absolute paths `C:\ConflictualMAS` of the old `main.cpp` are gone: the new `main.cpp` gets its build folder from CMake; data paths will come from the configuration.

This doc sticks to OSM. Flickr, used by DMAS, will later be one more `DataSource` and translator.

## Global diagram

The GIS prepares the physical environment once. Then, for every episode, Flink keeps time and the simulation does the work, while the method watches and decides.

```mermaid
flowchart TB
  OSM[("OpenStreetMap<br/>Kanto .osm.pbf")]

  subgraph GIS["GIS · C++ · prepares the map once"]
    SRC["«port» DataSource<br/>1. retrieve the source data"]
    TR["«port» GenericTranslator<br/>2. translate into a graph"]
    RS["RegionSaver / RegionLoader<br/>3. tiles in data/regions"]
    BM["Environment selector<br/>4. physical environment, e.g. Tokyo<br/>saved in data/area"]
  end

  subgraph FL["Apache Flink · Java · simulation clock"]
    direction LR
    AG["Agenda<br/>every event, sorted by step"]
    CLK["Clock<br/>orders: execute step t"]
  end

  subgraph SIM["Simulation · C++ (methods in C++ or Python)"]
    ENG["SimulationEngine<br/>executes the ordered step"]
    WS["Physical environment<br/>changes every step"]
    MP["«port» Method<br/>ALMAA, DMAS, …"]
  end

  EPF[("Episode file<br/>planned events")]
  LOG[("Event log<br/>results, replay")]

  OSM --> SRC
  SRC --> TR
  TR --> RS
  RS -->|"tiles of the area"| BM
  BM -->|"loaded at start"| WS
  EPF --> AG
  AG --> CLK
  CLK ==>|"1. execute step t"| ENG
  ENG ==>|"2. done(t) + future events"| AG
  ENG -->|"edges, congestion, agents"| WS
  WS -->|"read-only"| MP
  MP -->|"actions"| ENG
  AG -.-> LOG

  classDef port fill:#e8f0fe,stroke:#1a73e8,stroke-width:2px;
  classDef java fill:#fdf0e6,stroke:#e8710a,stroke-width:2px;
  classDef env fill:#e6f4ea,stroke:#1e8e3e,stroke-width:2px;
  class SRC,TR,MP port;
  class AG,CLK java;
  class WS env;
  style FL fill:#fff7f0,stroke:#e8710a,stroke-width:2px
```

- **GIS, once:** retrieve the OSM data, translate it into a graph, save it as region tiles. For an experiment, the physical environment loader cuts the area out of the tiles, the environment selector keeps what is asked, and the saver writes it in `data/area/`; that file never changes.
- **Flink is the clock:** (1) it orders the simulation to execute step t; (2) the simulation answers when done, with the events it has planned for later steps.
- **The physical environment** (in green) is loaded at the start of a run, with only what the experiment asked for, then changes at every step: added or closed edges, congestion, agent moves. Only the `SimulationEngine` writes it.
- **The method sits inside the simulation:** it reads the physical environment (read-only) and sends actions to the engine. How it represents the world internally is its own business.
- **Event log:** Flink keeps every event, for the results and for replay.

An `ExperimentRunner` reads the scenario config and plugs in the right adapters: which region, which area, which method. It is the only place that knows everyone.

## GIS focus — classes

Read the diagram from top to bottom: a source is retrieved and translated into the graph, the graph is saved as tiles, and the tiles an area touches are loaded to build a physical environment. One example only: OSM. The classes marked «planned» are not built yet.

```mermaid
classDiagram
  direction TB
  class DataSource {
    <<interface>>
    +fetch(region) path
  }
  class OsmSource {
    <<planned>>
  }
  class GenericTranslator~Structure~ {
    +translate(Structure) Structure
  }
  class OsmTranslator {
    +OsmTranslator(file, box)
    +translate(Graph) Graph
  }
  class GeospatialRegionReader {
    +read() tile size
  }
  class PhysicalEnvironmentReader {
    +read() area, what to take
  }
  class RegionSaver {
    +save(Graph) bool
  }
  class RegionLoader {
    +load(box) Graph
  }
  class PhysicalEnvironmentLoader {
    +load(area) PhysicalEnvironment
  }
  class PhysicalEnvironmentSaver {
    +save(PhysicalEnvironment) bool
  }
  class EnvironmentSelector {
    +translate(PhysicalEnvironment) PhysicalEnvironment
  }
  class Graph {
    +add_node(lat, lon, osm) id
    +add_edge(source, target, length_m, osm_way_id) id
    +node(id) Node
    +edge(id) Edge
    +way_of(edge_id) OsmWay
    +ways : OSM id to OsmWay
    +relations : OSM id to OsmRelation
  }
  class Node {
    +id
    +out_edges : list of Edge pointers
    +lat, lon
    +osm : OsmData
  }
  class Edge {
    +id
    +target : Node pointer
    +length_m
    +osm_way_id
  }
  class PhysicalEnvironment {
    +nodes() and edges() with the fields asked
  }

  DataSource <|.. OsmSource
  GenericTranslator <|-- OsmTranslator : Structure = Graph
  GenericTranslator <|-- EnvironmentSelector : Structure = PhysicalEnvironment
  DataSource ..> OsmTranslator : source file
  OsmTranslator ..> Graph : processes
  GeospatialRegionReader ..> RegionSaver : tile size
  GeospatialRegionReader ..> RegionLoader : tile size
  RegionSaver ..> Graph : saves as tiles
  RegionLoader ..> Graph : loads tiles
  PhysicalEnvironmentLoader ..> RegionLoader : tiles of the area
  PhysicalEnvironmentLoader ..> PhysicalEnvironment : creates
  EnvironmentSelector ..> PhysicalEnvironmentReader : settings
  PhysicalEnvironmentSaver ..> PhysicalEnvironment : one JSON in data/area
  Graph *-- "*" Node
  Graph *-- "*" Edge
  Node --> Edge : out_edges
  Edge --> Node : target
```

- `DataSource` (planned) retrieves the source file of one data type. `OsmSource` downloads the region's `.osm.pbf` extract from Geofabrik, once.
- Every translator inherits from `GenericTranslator<Structure>` (built, `src/GIS`): it takes a structure and returns it processed, the same structure in and out; its settings go in its constructor. `OsmTranslator` adds the OSM nodes of a box of a `.pbf`, the ways touching them and every relation to a `Graph` (no box: the whole file). A Flickr translator will be one more `GenericTranslator<Graph>`. See [explainations/GIS/generic_translator.md](explainations/GIS/generic_translator.md).
- `Graph` (built, `src/Structures`) holds the nodes and edges, linked by pointers, and every OSM datum. See [explainations/Structures/graph.md](explainations/Structures/graph.md).
- The readers (built, `src/Readers`) read the queries of `data/query/osmtograph/` and `data/query/graphtope/`; each inherits from `GenericReader`. See [explainations/Readers/generic_reader.md](explainations/Readers/generic_reader.md).
- `RegionSaver` and `RegionLoader` (built, `src/Savers`, `src/Loaders`) save the graph as tiles and load the tiles a box touches, with the tile size of the geospatial region reader; each inherits from `GenericSaver` or `GenericLoader`. Each tile also holds a copy of the nodes of other tiles linked to its own (`linked_nodes`), so no connection is lost between the files. See [explainations/Savers/region_saver.md](explainations/Savers/region_saver.md).
- The `PhysicalEnvironmentLoader` (built, `src/Loaders`) loads the area of the physical environment reader from the tiles, as a `PhysicalEnvironment` with every field. The `EnvironmentSelector` (built, `src/GIS`), a `GenericTranslator<PhysicalEnvironment>`, then keeps only what the reader asks for, and only its largest connected component. The `PhysicalEnvironmentSaver` (built, `src/Savers`) writes it in `data/area/<experiment>_<region>.json`. See [explainations/GIS/environment_selector.md](explainations/GIS/environment_selector.md).
- The scripts of `scripts/GIS` chain them: [OSM → Graph](explainations/scripts/GIS/osm_to_graph.md) and [Graph → physical environment](explainations/scripts/GIS/graph_to_physical_environment.md).

How to read the arrows: hollow triangle = inherits from (dashed: implements an interface); filled diamond = is made of; dashed arrow = uses or creates.

### Data formats and storage

| Data | Format | Where (example) | Kept |
| --- | --- | --- | --- |
| Source data | `.osm.pbf`, OSM's compressed binary format | `data/OSM/kanto-261203.osm.pbf` | Until a fresh download is wanted |
| Queries of the scripts | JSON written by hand | `data/query/osmtograph/geospatial_region_basic.json` | As long as needed |
| Region | JSON tiles (format in [region_saver.md](explainations/Savers/region_saver.md)) | `data/regions/40x60/53_139.json` | Until a newer OSM extract is used |
| Physical environment (area) | One JSON, header `area` first (format in [physical_environment_saver.md](explainations/Savers/physical_environment_saver.md)) | `data/area/basic_tokyo_station.json` | During the campaign, then deleted |
| Loaded graph | `Graph` in C++ (`src/Structures`) | Memory of the running program | One run |
| Physical environment during an episode, and its overlay | C++ structures (planned) | Memory | One episode |

The tiles are plain JSON, easy to check by hand. If they get too big (a tile of the Kanto can weigh hundreds of MB), nlohmann/json writes the same content in binary (CBOR) by changing one line in the saver and the loader.

### Queries

Two kinds of queries, each in its folder:

- The geospatial region query, in `data/query/osmtograph/` (see [geospatial_region_reader.md](explainations/Readers/geospatial_region_reader.md)), names the `.pbf`, the box translated and the tile size. The basic query keeps about 2 km around Tokyo Station.
- The area of an experiment is a box (`min_lat`, `min_lon`, `max_lat`, `max_lon`) written in the physical environment query, in `data/query/graphtope/` (see [physical_environment_reader.md](explainations/Readers/physical_environment_reader.md)), with its names `experiment` and `region`. The physical environment loader asks `RegionLoader` for the tiles the box touches, then keeps only what lies inside the box. Tokyo's 23 wards are roughly the box 35.52, 139.56, 35.82, 139.92, all in tile 53_139; the area must lie inside the box of the geospatial region query.

### What the physical environment takes from OSM

Nothing is filtered at translation: the graph keeps every OSM tag. Each physical environment chooses in its JSON which edges and nodes to keep (`edges`, `nodes`: tags written `key=value`) and which data they carry (`edge_length`, `edge_tags`, `edge_meta`, …), so changing it needs no recompiling. The tags from the slides, as an example:

| OSM tags | Used for |
| --- | --- |
| `highway=motorway`, `motorway_link` | Cars only |
| Other road `highway` values (`primary`, `residential`…) | Cars and small motorbikes |
| `highway=footway`, `pedestrian`, `steps` | Users on foot, for transfers |
| `railway=rail`, `subway`, `light_rail` | Trains |
| `maxspeed`, else the road type's legal speed (Japan: 60 km/h, 100 on motorways) | Speed = min(agent max speed, limit) |
| `oneway`, `access` | Respecting direction and restrictions |
| `amenity=parking` | Car boarding and alighting |
| `amenity=bicycle_parking` | Motorbike boarding and alighting |

Which agent type uses which edges (its OE) is decided inside each method, from these tags.

## GIS focus — data lifecycle

**When:** before and after the experiments. A region is translated once and completed as new extracts come (Kanto, then Tohoku); each experiment builds the physical environment it needs.

```mermaid
sequenceDiagram
  autonumber
  participant P as Person (queries in data/query/...)
  participant R as Script OSM to Graph
  participant D as data/ (disk)
  participant L as Script Graph to physical environment
  P->>R: chooses osmtograph/geospatial_region_basic.json (.pbf, box, tile size)
  R->>D: read the .pbf of data/OSM
  R->>R: OsmTranslator: the box into a Graph
  R->>D: RegionSaver: tiles in data/regions/40x60/, with their linked nodes
  P->>L: chooses graphtope/physical_environment_basic.json (names, area, what to take)
  L->>D: loader: tiles touched by the area (RegionLoader), cut at the box
  L->>L: EnvironmentSelector: keep what is asked, largest connected component
  L->>D: saver: data/area/basic_tokyo_station.json
  Note over D: the region tiles stay for the next campaign
```

- A region keeps every OSM datum of its box, so it is rebuilt only for a newer OSM extract or another box.
- The environment selector keeps only the largest connected component of what is asked, so every node of a
  physical environment can reach every other one (as the repo's `GeoBoxConnectivityTest` checked).
- At the end of a campaign, its files in `data/area/` can be deleted; the region tiles stay.

## Simulation and event stream — Apache Flink

Flink is the simulation's clock. It keeps the agenda of every event sorted by step, orders the C++ to execute one step, and waits for the answer before moving on. The C++ does the actual work. Java is used only here.

### Why this split

- **Flink handles only time:** the agenda and the clock. That is what the slides ask (task arrivals, agent updates, transfers and arrivals managed by Flink), and it keeps the Java side small.
- **Everything that needs the map or the agents stays in C++:** moves, edge loads and BPR travel times, metrics, and the manager's heatmaps, as in the repo today.
- **Room to grow:** if you later need analytics on large event volumes (heatmaps over many runs, live data), Flink can take them on without changing the C++ side.

### Who does what

| | Apache Flink (Java) | Simulation (C++) |
| --- | --- | --- |
| Owns | The agenda: every event, sorted by step | The physical state: agent positions, edge loads, overlay |
| Does | Sends "execute step t" with the events due at t; files the future events the C++ reports | Executes the step: applies events, asks the method, moves agents |
| Produces | The event log of the episode | `done(t)`, future events, metrics |
| Never does | Load the map, decide, compute travel times | Choose which step comes next |

### One simulation step

**When:** at every step of every episode.

```mermaid
sequenceDiagram
  autonumber
  participant F as Apache Flink (Java)<br/>agenda + clock
  participant E as SimulationEngine (C++)
  participant W as Physical environment<br/>(WorldState)
  participant M as Method
  F->>E: execute step t: events due at t
  E->>W: apply them (new tasks, congestion, added or closed edges)
  E->>M: decide for step t
  M->>W: read the current state (read-only)
  M-->>E: actions (assign, move, transfer)
  E->>W: move agents, update edge loads
  E->>F: done(t) + future events (e.g. agent 12 arrives at step t+40)
  F->>F: put future events in the agenda, move to step t+1
```

- Lockstep keeps runs reproducible: same episode, same order of events, same results. The paper relies on this: each episode is generated once and replayed for every method.
- Future events are how the C++ hands time back to Flink. When an agent starts a trip that takes 40 steps, the C++ reports "arrives at t+40", and Flink wakes it up at that step.

### Inside the Flink job

```mermaid
flowchart LR
  EPF[("Episode file<br/>tasks, congestion, incidents")]

  subgraph JOB["Flink job · Java 17 · one java -jar"]
    IN["Read events<br/>episode file + reports from C++"]
    AG["Agenda<br/>events sorted by step"]
    CLK["Clock<br/>next step once C++ is done"]
  end

  SIM["Simulation · C++"]
  LOG[("Event log")]

  EPF --> IN
  IN --> AG
  AG --> CLK
  CLK -->|"execute step t"| SIM
  SIM -->|"done(t) + future events"| IN
  AG -.-> LOG

  classDef java fill:#fdf0e6,stroke:#e8710a,stroke-width:2px;
  class IN,AG,CLK java;
```

Three small parts in one `java -jar`: read the events (episode file and C++ reports), keep the agenda sorted by step, and release the next step only when the C++ says it is done.

### Events

| Kind | Event | Sent by | Comes from |
| --- | --- | --- | --- |
| Planned in the episode file | `TaskAppeared`: pickup, delivery, reward, importance | `ScenarioGenerator` | Repo `ScheduledTask` |
| | `GhostLoad`: edge, load 1 to 5, start, end | `ScenarioGenerator` | Paper ghost traffic on hot ways |
| | `Incident`: closed edge, delay factor | `ScenarioGenerator` | Slides: delays, breakdowns |
| | `FleetChange`: agents added or removed | `ScenarioGenerator` | Repo `PhaseInfo` fleet ramp |
| Scheduled by the simulation | `AgentArrives`: agent, node, step | `SimulationEngine` | Repo edge-by-edge traversal |
| | `TransferReady`: user, from agent, to agent, node | `SimulationEngine` | Slides: transfers |
| Logged only | `TaskAssigned`, `PickedUp`, `Delivered`, `TaskDropped` | `SimulationEngine` | Paper task allocation |
| Control | `ExecuteStep(t)`, `StepDone(t)` | Flink, `SimulationEngine` | Lockstep |

### Compatibility between C++ and Java

1. **One contract.** `contracts/events.proto` is compiled to C++ and to Java by `protoc`. Nobody writes a copy by hand.
2. **One transport.** A local TCP socket. Each message is a Protobuf message preceded by its length, which both languages support out of the box (`writeDelimitedTo` / `parseDelimitedFrom` in Java, `SerializeDelimitedToOstream` / `ParseDelimitedFromZeroCopyStream` in C++).
3. **One clock.** Time is an integer step, never wall-clock time.
4. **Flink never loads the map.** Events only carry ids (agent, node, edge, task) and a step.
5. **Safe evolution.** Only add fields to the contract; never renumber or reuse one. Each message carries a `schema_version`.

### Light and easy to use

- The Flink job runs in local mode inside a single `java -jar`: no cluster, no Kafka, nothing to install besides Java 17, the default and recommended version for Flink 2.x ([Flink 2.0 release notes](https://apache.googlesource.com/flink/+show/master/docs/content/release-notes/flink-2.0.md)). The same jar can later run on a Flink cluster unchanged.
- Dependencies stay small. Java: Flink streaming, the Flink file connector, protobuf-java. C++: protobuf and a socket.
- Flink 2.x removed the old `SourceFunction` and `SinkFunction`, so the socket connector uses the new Source and Sink V2 APIs ([same release notes](https://apache.googlesource.com/flink/+show/master/docs/content/release-notes/flink-2.0.md)).
- In C++, the clock sits behind an `EventBus` port with two adapters: `FlinkEventBus`, the real one, and `InProcessEventBus`, a C++ agenda doing the same job without Java, for unit tests and quick debugging. A contract test checks that both give the same order of events.

### From the repo and the paper to the new design

| Today | Becomes |
| --- | --- |
| `EpisodeGenerator` produces `ScheduledTask`s; each episode is generated once and replayed | `ScenarioGenerator` writes the episode file that Flink replays |
| `GhostTrafficController` injects every ghost load at reset | `GhostLoad` events, released by Flink at their step |
| `process_arrivals(step)` checks every agent at every step | `AgentArrives` events, scheduled at the right step |
| Runner loop: `retry_deferred_tasks`, `on_objective_reached` | `SimulationEngine` step handlers |
| `CongestionMap`: load per edge and step, BPR cost | Stays in C++, in the `WorldState` overlay |
| Manager heatmaps and `Metrics.cpp` | Stay in C++, fed by the same events |

## Runtime environment — the physical environment

During a run there are two levels: the saved physical environment, which never changes, and the overlay on top of it, which changes at every step.

| Level | Contents | Written by | Changes |
| --- | --- | --- | --- |
| Saved physical environment (e.g. Tokyo, in `data/area/`) | Topology and the data its JSON asked for | The environment selector, once | Never: the file stays the same for the whole campaign |
| `WorldState`: the loaded physical environment + overlay | Added or closed edges, congestion, delays, breakdowns, agent positions | The `SimulationEngine` only, one step at a time when Flink orders it | At every step; reset = clear the overlay |

- **A change is an overlay entry:** an added edge is a new overlay edge, a closed road a flag, a delay a speed factor, congestion a load turned into a BPR cost. The saved file is never touched.
- **The method reads the physical environment (read-only) and sends actions** to the `SimulationEngine`, which checks them before applying them.
- **What the method keeps inside is its own business:** ALMAA's manager, DMAS's layers or any OE are built and updated inside the method, from what it reads.
- **Visualization** replays Flink's event log over the physical environment.

## Adding a source, an agent type, an event or a method

Each of these additions fits in one or two files, without touching the core.

**New source** (example: GTFS train timetables)

1. Write `GtfsSource`, which implements `DataSource` and downloads the timetable files.
2. Write `GtfsTranslator`, which inherits from `GenericTranslator<Graph>`: it takes the `Graph` and returns it with the timetables added.
3. Add it to the config; `RegionSaver` keeps the result in the tiles like any other region.
4. Add a test: a small frozen file as input, the expected graph as output.

**New agent type** (example: bicycle)

1. Declare it in the scenario config: speed range, capacity.
2. In each method that uses it, define its OE (allowed edges and boarding nodes, chosen from their OSM tags) inside the method.
3. If its behavior differs, add an agent class and register it in the simulation's entity registry.

**New event type** (example: a road closure announced in advance)

1. Add its message to `events.proto`.
2. Write it into the episode file, or have the C++ report it as a future event.
3. Flink orders it like any other event; the C++ handles it when its step comes.

**New method**

1. Implement `Method`: at each step, read the physical environment (read-only) and return actions.
2. If it needs its own view of the world (OEs, cost matrix, POI graph), build and update it inside the method.
3. Register it by name; the scenario config picks the method.
4. Pass the contract test suite shared by all methods.

The same principle applies inside a method. The slides fix the boundary "takes a set of candidates, returns the next (a, p)", where a is the next agent and p the drop-off point. This becomes a `TransferSelector` port, with one implementation per criterion: nearest, fastest, lower bound, lookahead.
