# task — something to bring from one node to another

Code: `src/Structures/task.hpp`, ids in `src/Structures/simulation_ids.hpp` · Tests: none (data only)

## What it is

A `Task` is a request: go from `origin` to `destination`, between the time it appears and its deadline. It is
generic: the same structure holds the trip of a user (S → D) and a pickup and delivery (pickup → delivery, as
`PDPTask` in ConflictualMAS). It is data only, written once by the episode. The [meta-agents](meta_agent.md) that
work on it keep its id in their `tasks`, and the nodes of the
[physical environment](physical_environment.md) can hold it, never its edges.

| Field | Holds |
| --- | --- |
| `id` | `TaskId` |
| `type` | free name from the experiment settings (`"trip"`, `"delivery"`, …), not used here |
| `origin` | node id where it starts (S, or the pickup) |
| `destination` | node id where it ends (D, or the delivery) |
| `release_s` | time it appears, in seconds |
| `deadline_s` | time it must be done by, in seconds |

```mermaid
classDiagram
  class Task {
    id : TaskId
    type : string
    origin : GeoId
    destination : GeoId
    release_s : int64
    deadline_s : int64
  }
  MetaAgent ..> Task : task ids
  Node ..> Task : task ids
```

## Functions

None: `Task` holds data only.

## Rules to know

- The deadline is an absolute time, not a duration.
- Its status (waiting, in progress, done, late) is not in the task: it comes from the agents and the events.
- `simulation_ids.hpp` holds the two ids of the simulation: `AgentId` and `TaskId` (`std::uint32_t`).
