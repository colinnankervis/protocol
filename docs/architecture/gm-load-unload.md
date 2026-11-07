# GM load / unload admin command

Post-Phase-1 GM commands that load or unload a singleton script in an agentworker slot. Companion to agent `docs/architecture/gm-load-unload.md`.

## Command shape

A small admin frame (or reuse of an existing GM frame) carries:

- worker name
- slot
- selector (script / key identity)
- `caste_id` (recorded, not yet used for routing)
- opcode (load or unload)

Communication routes the frame to the agenthost. The agenthost translates it into `PLANE_OP_LOAD` or `PLANE_OP_CLEAR`. No new world action ids are required. Simulation is not on this path.

## Status

The reply carries the same status codes Phase 1 already defines for LOAD and CLEAR. The client displays them to the GM.

## Out of scope

- Entity creation or destruction.
- Family demux or `actor_id` routing.
- Message service.
