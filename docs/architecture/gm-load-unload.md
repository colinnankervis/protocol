# GM load / unload / slots

Companion to agent `docs/architecture/gm-load-unload.md` and `phase2a-family-protocol.md`.

## Command shapes

- `slots <worker>` — one line per grid row, empty rows included.
- `loadagent <key> <script> <none|single|multi>`
- `loadfamily <family> <script> <none|single|multi>`
- `unloadagent <key>`
- `unloadfamily <caste_type>-<ordinal>`

The host chooses the slot. One load operation carries the kind, the key name, the script name, and the cap. The reply text carries placement, routing id, and display name.

`spawnunit <caste_id> <x> <y>` is a game-master world action. It is not this admin frame and it is not `PROTO_ACTION_CREATE`.

## Status

Load and unload replies use the Phase 1 status codes plus text that names a refused key, a full grid, or a bad cap. The slots reply is plain text.

## Running bytes

`proto_gm_admin` is 76 bytes with one name beside the worker and a `caste_id` the GM types. The running client parses `load <worker> <slot> <selector> <caste_id>`. The decided command needs the kind, two names, and the cap, and the host assigns the id and the slot. Widths of that change are part of the cut. Do not invent a second layout beside the one the cut specifies.

## Out of scope for this frame

- Creating or destroying a unit. That is `spawnunit` and unit death in `agent-spawn.md`.
- Message service.
