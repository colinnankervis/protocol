# GM load / unload / slots

Companion to agent `docs/architecture/gm-load-unload.md` and `phase2a-family-protocol.md`.

## Command shapes

- `slots <worker>` — one line per grid row, empty rows included.
- `load <key> <script>`
- `load <key> <script> <ordinal>`
- `load <key> <script> new`
- `unload <key> <caste_type>-<ordinal>`
- `drop <key> <caste_type>-<ordinal>`

`loadagent`, `loadfamily`, `unloadagent`, and `unloadfamily` are not commands.

The host chooses the lowest empty slot. `kind` is 0. The reply text carries placement, routing id, and display name. A bare load inserts when that script has no unplaced row, and reattaches the row when it is the only unplaced one. Two or more unplaced rows are status 4 `ambiguous`. `new` always inserts. An ordinal reattaches that display. Ordinal is one more than the maximum ordinal still stored for that agent and `caste_type`. The display split is the last `-` whose suffix is a decimal integer >= 1 with no leading zero. Unload keeps the `caste` row. `drop` deletes it.

`spawnunit <caste_id> <x> <y>` is a game-master world action. It is action 20. It is not this admin frame and it is not `PROTO_ACTION_CREATE`. `<caste_id>` is `caste.id`. The client may accept `spawnunit <display_name>` and still puts `caste.id` on the action.

## Status

Load and unload replies use the Phase 1 status codes plus text that names a refused key or a full grid. The 129th load on one host is status 4 `grid-full`. `workers` is 1..16 and `slots` is 1..8. Eight slots is per worker process. One host holds 128 castes. The slots reply is plain text.

## Running bytes

`proto_gm_admin` stays 108 bytes: `op`, `kind`, `reserved1` (must be 0), the three lengths, `ordinal`, then `worker[32]`, `key[32]`, and `script[32]`. `kind` is 0. Load leaves the worker name empty. The host assigns the slot and allocates `caste.id`. `proto_gm_reply` stays 520 bytes. The running client parses `load`, `load ... <ordinal>`, `load ... new`, `unload`, `drop`, and `slots <worker>`. After HELLO the worker sends `caste.id` as type 15 (8 bytes). Birth and death are type 16 (24 bytes). `caste.id` is not inside `LGN1`.

## Out of scope for this frame

- Creating or destroying a unit. That is `spawnunit` and unit death in `agent-spawn.md`.
- Message service.
