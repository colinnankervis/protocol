# Delta snapshots

A delta names a base world_version and lists only what changed.
Full snapshots remain the fallback. This is step 3 of the deferred
wire increments. No s-expression packet in this step. Resume-token
and version counters stay as they are.

## Frame

New type `PROTO_VIEW_DELTA` (or a flag on the existing snapshot).
Payload:

- `base_world_version` — the version this delta applies to
- `world_version` — the version after the ops
- `agent_version` — the observing agent's counter after the ops
- a sequence of ops: replace / add / remove for objects, cells,
  affordances, or cargo

A full snapshot is still sent on connect, on explicit request, and
when the delta would be larger than a full view.

## Rules

- Simulation emits a delta when the change set is small.
- Communication passes deltas through and honors a "request full"
  from the client or agent.
- The agent applies a delta only if its base matches the last applied
  world_version. Otherwise it ignores the delta and requests a full
  snapshot.
- The client applies a delta whose base matches the last applied
  world_version. Otherwise it leaves the image unchanged and requests
  a full snapshot. A generation that is not newer is ignored.

## Done

- A small change (one deer destroyed, one move) can be published as a
  delta that names the base world_version.
- An agent that holds that base applies the delta and advances.
- An agent that does not hold the base ignores the delta and requests
  a full snapshot.
- The harvest loop still completes on full snapshots.
