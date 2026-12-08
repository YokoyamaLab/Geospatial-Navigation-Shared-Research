# meta_agent — every agent of the simulation

Code: `src/Structures/meta_agent.hpp/.cpp`, ids in `src/Structures/simulation_ids.hpp` · Tests:
`tests/Structures/meta_agent/meta_agent_unit_test.cpp`, `meta_agent_relation_test.cpp` (test map:
`meta_agent_test_environment.hpp`)

## What it is

Every agent is a `MetaAgent`: a user on foot, a car, a train. A meta-agent can hold other meta-agents, its
members: a user who gets into a car becomes a member of the car. The group then moves as one agent, with the
`Mobility` of the agent that carries it, as the meta-agents of MA-CBS (Sharon et al. 2012). Members can
themselves hold members (a car carrying a user, inside a train), so combinations come by themselves.

| Input | Output |
| --- | --- |
| id, name, type, `Mobility`, start node | An agent on that node, with no task and no member |
| The physical environment and an edge | The agent and all its members on that edge, then on its target |
| The physical environment and another meta-agent on the same node | It becomes a member; `split` gives it back |

`Mobility` is how an agent moves and carries, given per type by the experiment settings:

| Field | Holds | Slides |
| --- | --- | --- |
| `speed_mps` | maximum speed, m/s | drawn in the type's range (bike 30–60 km/h, car 60–100, train 60–110) |
| `zones` | tags `key=value` of the edges it can use | bike: ordinary roads; car: roads and highways; train: railways; user: footways |
| `stops` | tags `key=value` of the nodes where agents get on and off, or `"*"` | car: `amenity=parking`; bike: `amenity=bicycle_parking`; train: `*` (anywhere on the track) |
| `capacity` | how many members it can carry | 1 for a vehicle, 0 for a user |

```mermaid
classDiagram
  class MetaAgent {
    id : AgentId
    name : string
    type : string
    mobility : Mobility
    tasks : set of TaskId
    position : GeoId
    is_moving : bool
    members : MetaAgent list
    can_use(edge) bool
    can_stop(node) bool
    take_task(task)
    drop_task(task)
    start_edge(environment, edge)
    arrive(environment)
    merge(environment, member)
    split(environment, id) MetaAgent
  }
  class Mobility {
    speed_mps : double
    zones : tags key=value
    stops : tags key=value, or *
    capacity : size_t
  }
  MetaAgent *-- Mobility
  MetaAgent o-- MetaAgent : members
  MetaAgent ..> PhysicalEnvironment : reads nodes and edges
```

```mermaid
flowchart LR
  U["user<br/>1.3 m/s, footways"] -->|"merge, on a parking"| M["car with the user<br/>20 m/s, roads"]
  C["car<br/>20 m/s, roads, capacity 1"] --> M
  M -->|"start_edge, arrive:<br/>the user moves too"| M
  M -->|"split(user), on a parking"| U2["user, where the car is"]
  M --> C2["car"]
```

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `MetaAgent(id, name, type, mobility, node)` | its data | an agent on `node`; throws `std::invalid_argument` if the speed is not above 0 |
| `id`, `name`, `type`, `mobility`, `tasks`, `members` | — | its data |
| `position` | — | the `GeoId` where it is: a node, or an edge while it moves |
| `is_moving` | — | `true` while on an edge: `position` is then an edge id |
| `can_use` | an edge of the physical environment | `true` if the edge has one tag of its zones |
| `can_stop` | a node of the physical environment | `true` if the node has one tag of its stops; with `"*"`, if one of the node's edges is in its zones |
| `take_task` / `drop_task` | task id | the task is added / removed; throws `std::invalid_argument` if it is already there / not there |
| `start_edge` | physical environment, edge id | it and all its members are on that edge; throws `std::logic_error` if already on an edge, `std::invalid_argument` if the edge does not leave its node or is outside its zones |
| `arrive` | physical environment | it and all its members are on the edge's target; throws `std::logic_error` if not on an edge |
| `merge` | physical environment, another meta-agent (`std::move`) | it becomes a member; throws `std::invalid_argument` if it is itself, `std::logic_error` if not on one of its stops, if the other is not on its node, or if it is full; on a throw the other agent is not lost |
| `split` | physical environment, id of a member | that member, removed, where the meta-agent is; throws `std::logic_error` if not on one of its stops, `std::invalid_argument` if not a member |

## Rules to know

- **One `GeoId` for its position:** a node id, or an edge id while it moves. Node ids and edge ids are counted
  apart (node 3 and edge 3 can both exist), so `is_moving` says which one it is.
- **A position change always reaches every member,** at every depth: a member is always where its meta-agent is.
- **The one that receives the merge carries:** its mobility is the group's; the members keep theirs and get it
  back after `split`.
- **Getting on and off only on a stop of the carrier,** and only when it is not on an edge (乗降場所 in the slides).
- **`capacity` counts the direct members:** a train of capacity 1 can carry a car that carries a user.
- **Each agent keeps its own tasks.** The tasks of a group are those of the meta-agent and of its members.
- Zones and stops are OSM tags read directly on the physical environment: the physical environment query must
  keep them (`railway`, `amenity`, …). `type` is a free name from the experiment settings, not used here.
- The meta-agent only reads the physical environment. Writing its id into the nodes and edges of the physical
  environment is done by whoever moves it.
- Not handled yet: `oneway` (the graph builds both directions of every way) and `access` restrictions.
