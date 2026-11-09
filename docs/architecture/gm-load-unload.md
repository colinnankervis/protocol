# GM load / unload / slots

Companion to agent `docs/architecture/gm-load-unload.md` and `phase2a-family-protocol.md`.

## Command shapes

- `slots <worker>` — one line per grid row, empty rows included.
- `load <key> <script>`
- `unload <key> <caste_type>-<ordinal>`

`loadagent`, `loadfamily`, `unloadagent`, and `unloadfamily` are not commands.

The host chooses the slot. One load names the key and the script. `kind` is 0. The reply text carries placement, routing id, and display name. The same script twice is two ordinals, for example `harvest-1` and `harvest-2`. Ordinal is one more than the maximum ordinal still stored for that agent and `caste_type`. The display split is the last `-` whose suffix is a decimal integer >= 1 with no leading zero.

`spawnunit <caste_id> <x> <y>` is a game-master world action. It is not built. It is not this admin frame and it is not `PROTO_ACTION_CREATE`. `<caste_id>` is `caste.id`.

## Status

Load and unload replies use the Phase 1 status codes plus text that names a refused key or a full grid. The 129th load on one host is status 4 `grid-full`. `workers` is 1..16 and `slots` is 1..8. Eight slots is per worker process. One host holds 128 castes. The slots reply is plain text.

## Running bytes

`proto_gm_admin` stays 108 bytes: `op`, `kind`, `reserved1` (must be 0), the three lengths, `ordinal`, then `worker[32]`, `key[32]`, and `script[32]`. `kind` is 0. Load leaves the worker empty. The host assigns the slot and allocates `caste.id`. `proto_gm_reply` stays 520 bytes. The running client parses `load`, `unload`, and `slots <worker>`. Frame widths stay TBD. This cut does not send `caste.id` after `LGN1`.

## Out of scope for this frame

- Creating or destroying a unit. That is `spawnunit` and unit death in `agent-spawn.md`. `spawnunit` is not built.
- Message service.
