# GM load / unload / slots admin command

Post-Phase-1 GM commands that inspect, load, or unload a singleton script in an agentworker slot. Companion to agent `docs/architecture/gm-load-unload.md`.

## Command shapes

- `slots <worker>` — query. Reply is one line per slot: slot, selector, `caste_id`, ready/not-ready.
- `load <worker> <slot> <selector> <caste_id>`
- `unload <worker> <slot>`

A small admin frame (or reuse of an existing GM frame) carries the fields. Communication routes it to the agenthost. The agenthost answers the query directly or translates load/unload into `PLANE_OP_LOAD` / `PLANE_OP_CLEAR`. No new world action ids are required. Simulation is not on this path.

## Status

Load and unload replies carry the same status codes Phase 1 already defines. The slots reply is plain text. The client displays either to the GM.

## Out of scope

- Entity creation or destruction.
- Family demux or `actor_id` routing.
- Message service.
