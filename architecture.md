# System Architecture (UML) — GIS focus (OSM)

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
| GIS | `src/GIS` | C++ | Downloads the map data of a region (e.g. Kanto), translates it into a graph, stores it, and cuts out the area an experiment needs (e.g. Tokyo). |
| Simulation | `src/Simulation` | C++ | Plays the physical world: agents move, tasks appear, roads get congested. |
| Event stream | — | Java, with Apache Flink | Keeps the simulation's clock: holds every event in time order and tells the C++ which step to execute next. |
| Methods | `src/Methods` | C++ or Python | The research (ALMAA, DMAS, …): see what happens and decide what the agents do. |

The parts talk through small, fixed contracts, so any part can be replaced without touching the others.

Words used in this doc:

- **Graph**: the directed graph of `src/Structures`: nodes, edges and every OSM datum (tags, metadata, ways, relations). See [explainations/Structures/graph.md](explainations/Structures/graph.md).
- **Region**: a whole OSM extract (e.g. Kanto) translated into a graph, every OSM datum kept. Stored in `data/regions/`.
- **Area (base map)**: the environment an experiment starts from, i.e. the piece of a region returned by a query (e.g. Tokyo out of Kanto). Stored in `data/area/`, named after its query. The file never changes.
- **Physical environment**: a lighter structure built from the area's graph, keeping only the nodes, edges and fields the experiment needs, as typed values (e.g. a speed limit as a number). During an episode it is the truth: it changes at every step (added or closed edges, congestion, agent positions). Only the simulation writes it; methods read it.
- **Overlay**: how the physical environment stores the changes of one episode, on top of the area it was built from.
- **Episode**: one complete run, fixed in advance by (city, scenario, seed) and replayed identically for every method.
- **Step**: the unit of simulated time. Every event carries the step at which it happens.
- **OE (operable environment)**: the part of the map one agent type can use. Each method computes its own.
- **Port and adapter**: an interface (port) and one implementation of it (adapter), e.g. `DataSource` and `OsmSource`.

## Repository layout

```
architecture.md        this file: explains the whole project
CMakeLists.txt         builds the code, main and the tests
main.cpp               entry point: launches tests, data processing and simulations
data/                  data used or produced, by type
  OSM/                 source extracts, e.g. kanto.pbf
  regions/             whole regions translated into a graph, e.g. kanto.json
  area/                areas cut out by a query, e.g. Area12345.json
  scripts/             settings JSON of the scripts, written by hand
src/                   code, one folder per module
  Structures/          graph.hpp, graph.cpp
  Readers/             generic_reader, and one reader per kind of script that inherits from it
  GIS/
  Simulation/
  Methods/
  EventLogsMetricsAnalytics/
tests/                 same module folders as src/
  test_support.hpp     CHECK macros shared by every test
  Structures/graph/    graph_unit_test.cpp, graph_relation_test.cpp
  Readers/             one folder per reader, e.g. physical_environment_reader/physical_environment_reader_unit_test.cpp
explainations/         same module folders as src/: one .md per component
  diagrams/            diagram sources (.mmd) and images
  Structures/          graph.md
  Readers/             generic_reader.md, one .md per reader
```

| Module | Role |
| --- | --- |
| `Structures` | Data structures shared by every module. Today: the graph. |
| `Readers` | Read the settings JSON of the scripts (`data/scripts/`): one reader per kind of script. |
| `GIS` | Retrieval, translation, storage and query of geospatial data. |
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

Needs CMake 3.20 or later, a C++20 compiler and nlohmann/json (`vcpkg install nlohmann-json:x64-windows`). From the root of the repo:

```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/libs/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
build\Debug\main.exe tests structures
```

On Linux or macOS, the last line is `./build/main tests structures`.

`main` is the entry point of the project:

| Command | Does |
| --- | --- |
| `main` | Shows the menu, then asks `<category> <action>` |
| `main help` | Shows the menu only |
| `main tests all` | Runs every test |
| `main tests structures` | Runs every test of `Structures` |
| `main tests structures-unit`, `main tests structures-relation` | Runs one level only |
| `main tests readers` | Runs every test of `Readers` |
| `main processing …`, `main simulation …` | Nothing yet |

- **Add an action:** one line in `print_menu()` and one `if` in the function of its category (`tests`, `processing` or `simulation`) in `main.cpp`.
- **Add a test file:** one block in `CMakeLists.txt` (`add_executable`, `target_link_libraries`, `add_test`, labels).
- **Run CTest directly:** `ctest --test-dir build -C Debug -L structures` (`-C Debug` is needed with Visual Studio).

## Status

| Part | State |
| --- | --- |
| `Structures`: graph | Built and tested (unit and relation tests) |
| `Readers`: generic reader, geospatial region reader, physical environment reader | Built and tested (unit tests) |
| `main.cpp` | Built: runs the tests; processing and simulation actions come with their modules |
| GIS: translator | Shape defined: `Translator::translate(Graph) → Graph`, one class per source. An OSM example exists, not yet in the repo |
| GIS: retrieval, storage, query | Planned |
| Physical environment | Planned: a lighter structure built from the graph |
| Simulation, event stream, methods | Planned, as described below |

## Principle

The whole system follows a **ports and adapters** architecture. The core defines interfaces (ports). Each data source and each method plugs in through an adapter. Adding a source or a method means writing an adapter, without touching anything else.

The GIS has four steps:

| Step | Role | Port (interface) | First adapter |
| --- | --- | --- | --- |
| Retrieval | Download the source data of a region (e.g. Kanto) | `DataSource` | `OsmSource`: Geofabrik `.osm.pbf` extract |
| Translation | Add the data of one source to the graph | `Translator`: takes a `Graph`, returns it processed | `OsmTranslator`: every OSM node, way and relation, with all tags and metadata |
| Storage | Keep each translated region and answer queries | `RawStore` | `JsonRawStore`: files in `data/regions/` and `data/area/`; later `HttpRawStore` on a server |
| Query | Cut out the area of an experiment (base map) | None: a `Query` object | — |

There are **two translation levels**. In the GIS: source data → the `Graph`. Inside each method: the method may translate what it reads into its own structure (OEs and cost matrix for ALMAA, POI graph for DMAS); that stays inside the method. The GIS knows neither the simulation nor the methods.

### What we keep from the ConflictualMAS repo

We keep these ideas, rewritten cleanly:

- Reading `.pbf` files with libosmium, which becomes `OsmSource` + `OsmTranslator`.
- The JSON graph cache (`GeoBoxManager`), which becomes `JsonRawStore`: regions and areas stay in JSON.
- Path searches (incremental Dijkstra, time-dependent A* with BPR), which become small helpers on the graph and the simulation's cost functions.
- Episodes generated in advance and replayed for every method (`EventStream.hpp`, `Episode.hpp`), which become the episode file replayed by Flink.

We redo:

- `MyHandler` (`Box.hpp`) reads, filters and builds the graph all at once. We split it into source, translator and store.
- `MyData` keeps no tags (road type, `maxspeed`, `oneway`) and its graph is undirected. The `is_valid_way_type` filter keeps only `highway`: no railways. The per-agent-type OEs from the slides cannot be derived from it. It is replaced by the `Graph` of `src/Structures`: directed, with every OSM datum, railways included.
- The absolute paths `C:\ConflictualMAS` of the old `main.cpp` are gone: the new `main.cpp` gets its build folder from CMake; data paths will come from the configuration.

This doc sticks to OSM. Flickr, used by DMAS, will later be one more `DataSource` and `Translator`.

## Global diagram

The GIS prepares the base map once. Then, for every episode, Flink keeps time and the simulation does the work, while the method watches and decides.

```mermaid
flowchart TB
  OSM[("OpenStreetMap<br/>Kanto .osm.pbf")]

  subgraph GIS["GIS · C++ · prepares the map once"]
    SRC["«port» DataSource<br/>1. retrieve the source data"]
    TR["«port» Translator<br/>2. translate into a graph"]
    RS["«port» RawStore<br/>regions and areas saved"]
    BM["Area (base map), e.g. Tokyo<br/>3. query result, file never changes"]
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
  RS -->|"query(area)"| BM
  BM -->|"built from it at start"| WS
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
  class SRC,TR,RS,MP port;
  class AG,CLK java;
  class WS env;
  style FL fill:#fff7f0,stroke:#e8710a,stroke-width:2px
```

- **GIS, once:** retrieve the OSM data, translate it into a graph, store it as a region; a query then cuts out the area (base map), whose file never changes.
- **Flink is the clock:** (1) it orders the simulation to execute step t; (2) the simulation answers when done, with the events it has planned for later steps.
- **The physical environment** (in green) is built from the area at the start of a run, with only what the experiment needs, then changes at every step: added or closed edges, congestion, agent moves. Only the `SimulationEngine` writes it.
- **The method sits inside the simulation:** it reads the physical environment (read-only) and sends actions to the engine. How it represents the world internally is its own business.
- **Event log:** Flink keeps every event, for the results and for replay.

An `ExperimentRunner` reads the scenario config and plugs in the right adapters: which region, which area, which method. It is the only place that knows everyone.

## GIS focus — classes

Read the diagram from top to bottom: a source is retrieved, translated into the graph, stored, then queried. One example only: OSM. Only the graph is built today; the classes marked «planned» are not.

```mermaid
classDiagram
  direction TB
  class GeoPipeline {
    <<planned>>
    +prepare(region)
    +create_area(name, Query) Graph
    +drop(name)
  }
  class DataSource {
    <<interface>>
    +fetch(region) path
  }
  class OsmSource {
    <<planned>>
    -extract_url : Geofabrik .osm.pbf URL
  }
  class Translator {
    <<interface>>
    +translate(Graph) Graph
  }
  class OsmTranslator {
    -source : path
  }
  class RawStore {
    <<interface>>
    +save(name, Graph)
    +load(name) Graph
    +query(Query) Graph
    +remove(name)
  }
  class JsonRawStore {
    <<planned>>
    -folder : path
  }
  class HttpRawStore {
    <<planned>>
    -server_url : url
  }
  class Query {
    <<planned>>
    +region : string
    +area : bbox or polygon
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

  GeoPipeline o-- DataSource
  GeoPipeline o-- Translator
  GeoPipeline --> RawStore
  DataSource <|.. OsmSource
  Translator <|.. OsmTranslator
  RawStore <|.. JsonRawStore
  RawStore <|.. HttpRawStore
  DataSource ..> Translator : source file
  Translator ..> Graph : processes
  RawStore o-- "*" Graph
  RawStore ..> Query : answers
  Graph *-- "*" Node
  Graph *-- "*" Edge
  Node --> Edge : out_edges
  Edge --> Node : target
  note for Query "Its result is an area (base map): a piece of a stored region, e.g. Tokyo out of Kanto"
```

- `DataSource` (planned) retrieves the source file of one data type. `OsmSource` downloads the region's `.osm.pbf` extract from Geofabrik, once.
- `Translator` takes a `Graph` and returns it processed with the data of one source; the settings of the source (file path, …) go in its constructor. `OsmTranslator` adds every OSM node, way and relation, with all tags and metadata. A Flickr translator will be one more class with the same shape.
- `Graph` (built, `src/Structures`) holds the nodes and edges, linked by pointers, and every OSM datum. See [explainations/Structures/graph.md](explainations/Structures/graph.md).
- `RawStore` (planned) saves regions and areas and answers `Query`s: `JsonRawStore` as files in `data/regions/` and `data/area/`, `HttpRawStore` later through a server.
- `GeoPipeline` (planned) chains it all: `prepare` (retrieve, translate, save the region), `create_area` (query), `drop` (delete an area).

How to read the arrows: dashed with a hollow triangle = implements an interface; solid with a hollow triangle = is a kind of; filled diamond = is made of; hollow diamond = holds; dashed arrow = uses or creates.

### Data formats and storage

| Data | Format | Where (example) | Kept |
| --- | --- | --- | --- |
| Source data | `.osm.pbf`, OSM's compressed binary format | `data/OSM/kanto.pbf` | Until a fresh download is wanted |
| Region | JSON, to define with the storage step | `data/regions/kanto.json` | Until a newer OSM extract is used |
| Area (base map) | Same format, only the queried area | `data/area/Area12345.json`, named after its query | During the campaign, then deleted |
| Loaded graph | `Graph` in C++ (`src/Structures`) | Memory of the running program | One run |
| Physical environment and overlay | C++ structures (planned) | Memory | One episode |

The file format is not fixed yet: it will be defined with the storage step, and it must keep everything the graph holds. GeoJSON is a candidate: it is plain JSON, a standard, and QGIS or any web map opens it directly (coordinates are written [longitude, latitude]). A whole region makes a large file; it can be compressed (`.gz`) without changing the format.

### Queries, locally or on a server

A query is a small JSON object. The same query will work on a local folder and on a server, because both stores implement `RawStore`. Its fields will be fixed with the query module; at least:

```json
{
  "region": "kanto",
  "area": { "bbox": [139.56, 35.52, 139.92, 35.82] }
}
```

- The box above is roughly Tokyo's 23 wards, as [west, south, east, north].
- **Locally**, `JsonRawStore.query` reads the region file, keeps the elements inside the area and writes them as a new file in `data/area/`: the area.
- **On a server**, `HttpRawStore` sends the same JSON to the GIS server (for example `POST /query`) and receives the area. The server runs the same C++ query code on its own copy of the regions.
- Each run loads the area into memory as a `Graph`; the physical environment is then built from it. The file stays as it is.

### OSM tags used by the physical environment

The graph keeps every OSM tag: nothing is filtered at translation. These rules, taken from the slides, will be used when building the physical environment (planned), to choose which edges and nodes each agent type uses. They will live in a config file, so changing one needs no recompiling.

| OSM tag | Gives | Used for |
| --- | --- | --- |
| `highway=motorway`, `motorway_link` | `MOTORWAY` edge | Cars only |
| Other road `highway` values (`primary`, `residential`…) | `ROAD` edge | Cars and small motorbikes |
| `highway=footway`, `pedestrian`, `steps` | `FOOTWAY` edge | Users on foot, for transfers |
| `railway=rail`, `subway`, `light_rail` | `RAIL` edge | Trains |
| `maxspeed`, else the road type's legal speed | `maxspeed_kmh` | Speed = min(agent max speed, limit) |
| `oneway`, `access` | `oneway`, allowed directions | Respecting direction and restrictions |
| `amenity=parking` | `PARKING` node | Car boarding and alighting |
| `amenity=bicycle_parking` | `BIKE_PARKING` node | Motorbike boarding and alighting |

## GIS focus — data lifecycle

**When:** before and after the experiments, once per campaign. A region is downloaded and translated once; each campaign queries the area it needs and deletes it at the end.

```mermaid
sequenceDiagram
  autonumber
  participant X as ExperimentRunner
  participant G as GeoPipeline
  participant D as RawStore (disk)
  participant O as OSM (Geofabrik)
  X->>G: prepare("Kanto")
  G->>D: Kanto region already there?
  opt first time only
    G->>O: download kanto.pbf
    G->>G: translate into a Graph
    G->>D: save the Kanto region (data/regions/)
  end
  X->>G: create_area("tokyo", Tokyo query)
  G->>D: query(Tokyo area)
  D-->>X: Tokyo area (data/area/), reused by every scenario
  Note over X: run every scenario on "tokyo"
  X->>G: drop("tokyo")
  Note over G,D: the Kanto region stays for the next campaign
```

- A region keeps every OSM datum, so it is rebuilt only for a newer OSM extract.
- Connectivity is checked when the physical environment is built, for each agent type, as the repo's `GeoBoxConnectivityTest` does.
- `drop` deletes only the area. A new campaign on Tokyo, or on another part of Kanto, downloads nothing.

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

During a run there are two levels: the base map, which never changes, and the physical environment built on top of it, which changes at every step.

| Level | Contents | Written by | Changes |
| --- | --- | --- | --- |
| Area / base map (e.g. Tokyo) | The graph: topology and every OSM datum | The GIS, once, by a query | Never: the file stays the same for the whole campaign |
| Physical environment (`WorldState`: lighter structure built from the area + overlay) | Added or closed edges, congestion, delays, breakdowns, agent positions | The `SimulationEngine` only, one step at a time when Flink orders it | At every step; reset = clear the overlay |

- **A change is an overlay entry:** an added edge is a new overlay edge, a closed road a flag, a delay a speed factor, congestion a load turned into a BPR cost. The base map file is never touched.
- **The method reads the physical environment (read-only) and sends actions** to the `SimulationEngine`, which checks them before applying them.
- **What the method keeps inside is its own business:** ALMAA's manager, DMAS's layers or any OE are built and updated inside the method, from what it reads.
- **Visualization** replays Flink's event log over the area.

## Adding a source, an agent type, an event or a method

Each of these additions fits in one or two files, without touching the core.

**New source** (example: GTFS train timetables)

1. Write `GtfsSource`, which implements `DataSource` and downloads the timetable files.
2. Write `GtfsTranslator`, which implements `Translator`: it takes the `Graph` and returns it with the timetables added.
3. Add it to the config; the store keeps the result like any other region.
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
