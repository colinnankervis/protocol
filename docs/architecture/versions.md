# World-version and agent-version

Explicit counters, separate from `generation` and `sim_tick`.
Stamped on the snapshot and on every RESULT.
This is step 2 of the deferred wire increments. No deltas and no
s-expression packet in this step. The resume-token work stays as-is.

## Counters

- `world_version` — global. Advances when the world itself changes
  (entity created or destroyed, terrain change, or any inventory change
  visible to other observers). Owned by simulation.
- `agent_version` — per agent. Advances when that agent’s own observable
  state changes (position, inventory, vitals). Owned by simulation.

Neither is `generation` (snapshot publish counter) or `sim_tick`
(ruleset clock).

## Layout

Add both fields to `proto_view_snapshot` and to `proto_view_result`
(and therefore to `proto_map5_result`, which must stay the same size
as the view result).

```c
typedef struct proto_view_snapshot {
    uint64_t generation;
    uint32_t flags;
    uint32_t cell_count;
    uint32_t object_count;
    uint32_t ruleset_id;
    uint32_t reserved;
    uint64_t sim_tick;
    uint64_t world_version;
    uint64_t agent_version;
} proto_view_snapshot;
```

`proto_view_result` gains the same two `uint64_t` fields.
Update size asserts. This is a coordinated layout change.

## Rules

- Simulation maintains the counters and stamps them on every published
  snapshot and every RESULT.
- Communication passes them through. It does not interpret them.
- The agent copies them onto the request it sends and treats a RESULT
  whose versions are older than the ones the request was issued against
  as stale.
- The client may ignore them. The fields must still be present so the
  frame parses.

## Done

- Destroying a deer or creating a hall bumps `world_version`.
- An agent’s position or inventory change bumps that agent’s
  `agent_version`.
- Snapshot and RESULT both carry the counters.
- The harvest loop still completes and still rebinds on a destroyed deer.
