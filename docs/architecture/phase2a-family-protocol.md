# Phase 2a: Family key sharing and actor_id tagging

Protocol / communication-daemon side. Companion to agent `phase2b-worker-demux.md` and the simulation/communication notes.

## Entity creation

The simulation controls create/destroy of entities, including map placement. A new entity is created with:

- `family_membership`
- `caste_type`
- `actor_id` (1:1 with `entity_id` in the sim)

`family_membership` tells communication which connection(s) to use. `caste_type` selects the lane. A Lisp script is responsible for one or more `actor_id`s of the same `caste_type`.

## Views

Each `actor_id` receives its own snapshots/deltas for its body, based on its location in the simulation.

## Connections

Communication accepts multiple concurrent logins for the same family key. Caps on concurrent connections per family key are specified in `agenthost.conf` and enforced by communication (or by the agenthost refusing to spawn beyond the cap).

## Routing

A protocol message from the simulation is routed to the connection for the family; the worker C-layer updates its roster. `actor_id` is required on every routing frame.

## Frame layouts

Concrete layout changes (adding `actor_id`, `family_membership`, `caste_type` / `caste_id` where missing on snapshot, command, result, reject, capability-request, delta, and the new spawn/death frames) are TBD and will be developed with the protocol and communication implementers.

## Done

- Multiple concurrent family-key connections accepted.
- Per-`actor_id` views.
- Spawn/death and ordinary frames route by family + `actor_id`.
- Caps respected.
- Singleton remains the degenerate one-actor case.
