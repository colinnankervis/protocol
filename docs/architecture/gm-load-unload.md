# GM load / unload / slots

Companion to agent `docs/architecture/gm-load-unload.md` and `phase2a-family-protocol.md`.

## Command shapes

- `slots <worker>` — one line per grid row, empty rows included.
- `loadagent <key> <script>`
- `loadfamily <family> <script>`
- `unloadagent <key>`
- `unloadfamily <caste_type>-<ordinal>`

The host chooses the slot. One load operation carries the kind, the key name, and the script name. The reply text carries placement, routing id, and display name.

`spawnunit <caste_id> <x> <y>` is a game-master world action. It is not this admin frame and it is not `PROTO_ACTION_CREATE`.

## Status

Load and unload replies use the Phase 1 status codes plus text that names a refused key or a full grid. The slots reply is plain text.

## Running bytes

`proto_gm_admin` is 108 bytes: `op`, `kind`, `reserved1` (must be 0), the three lengths, `ordinal`, then `worker[32]`, `key[32]`, and `script[32]`. Load leaves the worker empty. The host assigns the slot and, for a family, `caste.id`. `proto_gm_reply` stays 520 bytes. The running client parses `loadagent`, `loadfamily`, `unloadagent`, `unloadfamily`, and `slots <worker>`. System-frame, entity-frame, and post-login caste-id registration widths stay TBD.

## Out of scope for this frame

- Creating or destroying a unit. That is `spawnunit` and unit death in `agent-spawn.md`.
- Message service.
