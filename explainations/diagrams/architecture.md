# System Architecture (UML) — GIS focus (OSM)

> **Using these diagrams elsewhere.** Every diagram below is plain [Mermaid](https://mermaid.js.org) code.
> - **GitHub / GitLab**: commit this file (e.g. `docs/system/architecture.md`); the ```` ```mermaid ```` blocks render automatically.
> - **Mermaid Live Editor** ([mermaid.live](https://mermaid.live)): paste one block to edit it visually and export PNG/SVG.
> - **draw.io / diagrams.net**: *Arrange > Insert > Advanced > Mermaid*, then paste a block.
> - **VS Code**: the *Markdown Preview Mermaid Support* extension previews this file.

## In one minute

The system has four parts. Each has one job and one language:

| Part | Language | Job |
| --- | --- | --- |
| GIS | C++ | Downloads the map data of a region (e.g. Kanto), translates it into a graph, stores it, and cuts out the area an experiment needs (e.g. Tokyo). |
| Simulation | C++ | Plays the physical world: agents move, tasks appear, roads get congested. |
| Event stream | Java, with Apache Flink | Keeps the simulation's clock: holds every event in time order and tells the C++ which step to execute next. |
| Methods | C++ or Python | The research (ALMAA, DMAS, …): see what happens and decide what the agents do. |

The parts talk through small, fixed contracts, so any part can be replaced without touching the others.

Words used in this doc:

- **Dataset**: a region translated into our structure (a graph for OSM data), made of features (nodes and edges) and stored as GeoJSON.
- **Base map**: the environment an experiment starts from, i.e. the piece of a dataset returned by a query (e.g. Tokyo out of Kanto). The file never changes; each run works on its own copy.
- **Physical environment**: the simulation's copy of the base map during an episode, i.e. the truth. It changes at every step: added or closed edges, congestion, agent positions. Only the simulation writes it; methods read it.
- **Overlay**: how the physical environment stores the changes of one episode, on top of the base map.
- **Episode**: one complete run, fixed in advance by (city, scenario, seed) and replayed identically for every method.
- **Step**: the unit of simulated time. Every event carries the step at which it happens.
- **OE (operable environment)**: the part of the map one agent type can use. Each method computes its own.
- **Port and adapter**: an interface (port) and one implementation of it (adapter), e.g. `DataSource` and `OsmSource`.

## Principle

The whole system follows a **ports and adapters** architecture. The core defines interfaces (ports). Each data source and each method plugs in through an adapter. Adding a source or a method means writing an adapter, without touching anything else.

The GIS has four steps:

| Step | Role | Port (interface) | First adapter |
| --- | --- | --- | --- |
| Retrieval | Download the source data of a region (e.g. Kanto) | `DataSource` | `OsmSource`: Geofabrik `.osm.pbf` extract |
| Translation | Turn the source data into our structure, with the geospatial information we need | `Translator` | `OsmGraphTranslator`: OSM tags → graph |
| Storage | Keep each translated dataset and answer queries | `RawStore` | `JsonRawStore`: GeoJSON files; later `HttpRawStore` on a server |
| Query | Cut out the area of an experiment: the base map | None: a `Query` object | — |

There are **two translation levels**. In the GIS: OSM data → a graph dataset. Inside each method: the method may translate what it reads into its own structure (OEs and cost matrix for ALMAA, POI graph for DMAS); that stays inside the method. The GIS knows neither the simulation nor the methods.

### What we keep from the ConflictualMAS repo

We keep these ideas, rewritten cleanly:

- Reading `.pbf` files with libosmium, which becomes `OsmSource` + `OsmGraphTranslator`.
- The JSON graph cache (`GeoBoxManager`), which becomes `JsonRawStore`: datasets stay in JSON.
- Path searches (incremental Dijkstra, time-dependent A* with BPR), which become small helpers on the graph and the simulation's cost functions.
- Episodes generated in advance and replayed for every method (`EventStream.hpp`, `Episode.hpp`), which become the episode file replayed by Flink.

We redo:

- `MyHandler` (`Box.hpp`) reads, filters and builds the graph all at once. We split it into source, translator and store.
- `MyData` keeps no tags (road type, `maxspeed`, `oneway`) and its graph is undirected. The `is_valid_way_type` filter keeps only `highway`: no railways. The per-agent-type OEs from the slides cannot be derived from it.
- The absolute paths `C:\ConflictualMAS` in `main.cpp` move to configuration.

This doc sticks to OSM. Flickr, used by DMAS, will later be one more `DataSource` and `Translator`.

## Global diagram

The GIS prepares the base map once. Then, for every episode, Flink keeps time and the simulation does the work, while the method watches and decides.

```mermaid
flowchart TB
  OSM[("OpenStreetMap<br/>Kanto .osm.pbf")]

  subgraph GIS["GIS · C++ · prepares the map once"]
    SRC["«port» DataSource<br/>1. retrieve the source data"]
    TR["«port» Translator<br/>2. translate into a graph"]
    RS["«port» RawStore<br/>datasets saved as GeoJSON"]
    BM["Base map, e.g. Tokyo<br/>3. query result, file never changes"]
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
  BM -->|"copied at start"| WS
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

- **GIS, once:** retrieve the OSM data, translate it into a graph, store it as GeoJSON; a query then cuts out the base map. The base map file never changes.
- **Flink is the clock:** (1) it orders the simulation to execute step t; (2) the simulation answers when done, with the events it has planned for later steps.
- **The physical environment** (in green) starts as a copy of the base map and changes at every step: added or closed edges, congestion, agent moves. Only the `SimulationEngine` writes it.
- **The method sits inside the simulation:** it reads the physical environment (read-only) and sends actions to the engine. How it represents the world internally is its own business.
- **Event log:** Flink keeps every event, for the results and for replay.

An `ExperimentRunner` reads the scenario config and plugs in the right adapters: which dataset, which base map, which method. It is the only place that knows everyone.

## GIS focus — classes

Read the diagram from top to bottom: a source is retrieved, translated into our structure, stored, then queried. One example only: OSM.

```mermaid
classDiagram
  direction TB
  class GeoPipeline {
    +prepare(region)
    +create_base_map(name, Query) GraphDataset
    +drop(name)
  }
  class DataSource {
    <<interface>>
    +fetch(region) path
  }
  class OsmSource {
    -extract_url : Geofabrik .osm.pbf URL
  }
  class Translator {
    <<interface>>
    +translate(path) RawDataset
  }
  class OsmGraphTranslator {
    -tag_rules : TagRules
  }
  class RawStore {
    <<interface>>
    +save(name, RawDataset)
    +load(name) RawDataset
    +query(Query) RawDataset
    +remove(name)
  }
  class JsonRawStore {
    -folder : path
  }
  class HttpRawStore {
    <<planned>>
    -server_url : url
  }
  class Query {
    +dataset : string
    +area : bbox or polygon
    +edge_kinds : set
    +largest_component : bool
  }
  class RawDataset {
    <<abstract>>
    +name : string
    +source : string
    +created_at : date
    +features : list~RawFeature~
  }
  class GraphDataset {
    +nodes() list~NodeFeature~
    +edges() list~EdgeFeature~
    +out_edges(node_id) list~EdgeFeature~
  }
  class RawFeature {
    <<abstract>>
    +id : int64
    +osm_id : int64
  }
  class NodeFeature {
    +lat : double
    +lon : double
    +kinds : PARKING, BIKE_PARKING, STATION
  }
  class EdgeFeature {
    +from : node id
    +to : node id
    +kind : ROAD, MOTORWAY, RAIL, FOOTWAY
    +length_m : float
    +maxspeed_kmh : float
    +oneway : bool
  }

  GeoPipeline o-- DataSource
  GeoPipeline o-- Translator
  GeoPipeline --> RawStore
  DataSource <|.. OsmSource
  Translator <|.. OsmGraphTranslator
  RawStore <|.. JsonRawStore
  RawStore <|.. HttpRawStore
  DataSource ..> Translator : source file
  Translator ..> RawDataset : «create»
  RawStore o-- "*" RawDataset
  RawStore ..> Query : answers
  RawDataset <|-- GraphDataset
  RawDataset *-- "*" RawFeature
  RawFeature <|-- NodeFeature
  RawFeature <|-- EdgeFeature
  note for Query "Its result is the base map: a piece of a stored dataset, e.g. Tokyo out of Kanto"
```

- `DataSource` retrieves the source data of one data type. `OsmSource` downloads the region's `.osm.pbf` extract from Geofabrik, once.
- `Translator` turns that file into our structure, with the geospatial information we need. `OsmGraphTranslator` reads the OSM elements with libosmium and builds a `GraphDataset`, following the tag rules below.
- `RawDataset` is a translated dataset built on one structure; for OSM, a `GraphDataset`. It is made of `RawFeature`s: `NodeFeature`s (points) and `EdgeFeature`s (road or rail segments).
- `RawStore` saves datasets and answers `Query`s. `JsonRawStore` keeps them as GeoJSON files; `HttpRawStore` will do the same through a server.
- `GeoPipeline` chains it all: `prepare` (retrieve, translate, save), `create_base_map` (query), `drop` (delete).

How to read the arrows: dashed with a hollow triangle = implements an interface; solid with a hollow triangle = is a kind of; filled diamond = is made of; hollow diamond = holds; dashed arrow = uses or creates.

### Data formats and storage

| Data | Format | Where (example) | Kept |
| --- | --- | --- | --- |
| Source data | `.osm.pbf`, OSM's compressed binary format | `data/sources/osm/kanto-latest.osm.pbf` | Until a fresh download is wanted |
| Dataset | GeoJSON, one file per dataset | `data/datasets/osm_kanto.geojson` | Until the source or the tag rules change |
| Base map | Same GeoJSON, only the queried area | `data/basemaps/tokyo.geojson` | During the campaign, then deleted |
| Loaded graph | `GraphDataset` in C++ (adjacency lists) | Memory of the running simulation | One run |
| Overlay | C++ structures in `WorldState` | Memory | One episode |

GeoJSON is plain JSON, like the repo's cache today, and it is a standard: QGIS or any web map opens it directly. Each `RawFeature` is one GeoJSON feature, a geometry plus properties. Coordinates are written [longitude, latitude].

```json
{
  "type": "FeatureCollection",
  "dataset": { "name": "osm_kanto", "source": "kanto-latest.osm.pbf",
               "created_at": "2026-12-01", "tag_rules_version": 1 },
  "features": [
    { "type": "Feature", "id": "n1",
      "geometry": { "type": "Point", "coordinates": [139.7671, 35.6812] },
      "properties": { "feature": "node", "osm_id": 1234567, "kinds": ["STATION"] } },
    { "type": "Feature", "id": "e1",
      "geometry": { "type": "LineString",
                    "coordinates": [[139.7671, 35.6812], [139.7690, 35.6801]] },
      "properties": { "feature": "edge", "osm_id": 7654321, "from": "n1", "to": "n2",
                      "kind": "ROAD", "length_m": 212.4, "maxspeed_kmh": 40,
                      "oneway": false } }
  ]
}
```

A whole region makes a large file. If it gets too big, compress it (`.geojson.gz`); the format stays the same.

### Queries, locally or on a server

A query is a small JSON object. The same query works on a local folder today and on a server later, because both stores implement `RawStore`.

```json
{
  "dataset": "osm_kanto",
  "area": { "bbox": [139.56, 35.52, 139.92, 35.82] },
  "edge_kinds": ["ROAD", "MOTORWAY", "RAIL", "FOOTWAY"],
  "largest_component": true
}
```

- The box above is roughly Tokyo's 23 wards, as [west, south, east, north].
- **Locally**, `JsonRawStore.query` reads the dataset file, keeps the features inside the area and returns them as a new GeoJSON: the base map.
- **On a server**, `HttpRawStore` sends the same JSON to the GIS server (for example `POST /query`) and receives the base map as GeoJSON. The server runs the same C++ query code on its own copy of the datasets.
- Each run loads the base map into memory as a `GraphDataset`. It becomes the physical environment, which the simulation changes during the run. The file stays as it is.

### OSM tag rules

`OsmGraphTranslator` follows these rules, taken from the slides. They live in a config file, so changing one needs no recompiling.

| OSM tag | Becomes | Used for |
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
  G->>D: Kanto dataset already there?
  opt first time only
    G->>O: download kanto-latest.osm.pbf
    G->>G: translate into a graph dataset
    G->>D: save Kanto dataset (GeoJSON)
  end
  X->>G: create_base_map("tokyo", Tokyo query)
  G->>D: query(Tokyo area)
  D-->>X: Tokyo base map (GeoJSON), reused by every scenario
  Note over X: run every scenario on "tokyo"
  X->>G: drop("tokyo")
  Note over G,D: the Kanto dataset stays for the next campaign
```

- A dataset records the version of the tag rules it was built with. Changing a rule rebuilds it.
- After translation, the graph is checked for connectivity, as the repo's `GeoBoxConnectivityTest` does.
- `drop` deletes only the base map. A new campaign on Tokyo, or on another part of Kanto, downloads nothing.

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
| Base map (e.g. Tokyo) | Topology, road types, speed limits | The GIS, once, by a query | Never: the file stays the same for the whole campaign |
| Physical environment (`WorldState` = base map + overlay) | Added or closed edges, congestion, delays, breakdowns, agent positions | The `SimulationEngine` only, one step at a time when Flink orders it | At every step; reset = clear the overlay |

- **A change is an overlay entry:** an added edge is a new overlay edge, a closed road a flag, a delay a speed factor, congestion a load turned into a BPR cost. The base map file is never touched.
- **The method reads the physical environment (read-only) and sends actions** to the `SimulationEngine`, which checks them before applying them.
- **What the method keeps inside is its own business:** ALMAA's manager, DMAS's layers or any OE are built and updated inside the method, from what it reads.
- **Visualization** replays Flink's event log over the base map, which is already GeoJSON.

## Adding a source, an agent type, an event or a method

Each of these additions fits in one or two files, without touching the core.

**New source** (example: GTFS train timetables)

1. Write `GtfsSource`, which implements `DataSource` and downloads the timetable files.
2. Write `GtfsTranslator`, which implements `Translator` and builds a dataset in the structure you choose, e.g. extra `RAIL` edges with their timetables.
3. Add it to the config. `JsonRawStore` stores it like any other dataset.
4. Add a test: a small frozen file as input, the expected dataset as output.

**New agent type** (example: bicycle)

1. Declare it in the scenario config: speed range, capacity.
2. In each method that uses it, define its OE (allowed edge kinds, boarding node kinds) inside the method.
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

## Open points

- [ ] Query area: a bounding box, or an administrative polygon taken from OSM (e.g. Tokyo's 23 wards)? Edges crossing it: drop them or keep them?
- [ ] File size: a whole region in GeoJSON is large. Compress it (`.geojson.gz`) or split it by area?
- [ ] GIS server: where will it run, and who can query it?
- [ ] When to delete a base map: an explicit `drop` at the end of the campaign, or automatically when no scenario uses it any more?
- [ ] Lockstep costs one round trip per step on localhost. If episodes have very many steps, should one order cover several steps?
- [ ] Should the simulation check that a move is physically possible (a car on a rail edge), or trust the methods?
- [ ] Partial information: the paper's manager only learns events when they arrive. Does each method limit what it reads itself, or should the read-only view hide part of the state?
- [ ] The name "OE" still means two things: in the slides, an agent type's travel area; in the repo (`OperableEnvironment`), an agent's cost matrix. Proposal: `OperableEnv` and `LocalCostMatrix`.
- [ ] Small-motorbike parking: the slides cite `bicycle_parking`, but OSM also has `amenity=motorcycle_parking`. Keep one or both?
- [ ] Users' walking rules (distance × 1.3 ÷ 80 m/min, 500 m max): in the simulation, as physical walking time, or in each method?
