# Ruleset 6 + STR6

The live policy is `ruleset/docs/architecture/ruleset6.md`. Phase 1 (centered 9×9) is what communication sends now. Phase 2 is the system-channel belief-map framing below. Phase 3 is the viewport fan-out below.

## Store format

STR6 (magic STR6, version 1):
- Section 1: MAP6 cells
- Section 2: OBJ6 entities

MAP6 header (40 bytes) adds `world_gen` (constant world-instance identity).
MAP6 cell is 24 bytes: x, y, terrain_id, flags, watermark (sim_tick of last write).
The entity prefix is 12 bytes (`PROTO_OBJ6_ENTITY_BYTES`, `proto_obj6_entity`): `object_id`, `comp_count`, `reserved`. A component is `uint16 type`, `uint16 size`, then `size` payload bytes padded up to a multiple of 4. The types are position (1), kind (2), name (3), quantity (4), capacity (5), inventory (6), account (7), vitals (8, `PROTO_COMP_VITALS`), and identity (9, `PROTO_COMP_IDENTITY`). Vitals and identity travel together. A hall, an item, and a corpse store neither.

The published cache keeps `PROTO_MAP6_OBJECT_CAP` (512) object slots. After those slots the trailer is `proto_map6_tail`, then `proto_map6_pub`, `proto_map6_result`, one `proto_map6_affords`, one `proto_map6_cargos`, and one `proto_map6_publish`. The layout is `docs/architecture/map6.md`.

terrain_id 0 is reserved for belief maps and means “never observed.” World stores never use it.

## Channels

- System channel: caste-wide or login-wide resources not bound to any actor_id. The initial belief-map load and later refresh requests travel here.
- Actor channel: per-entity traffic. Viewport snapshots, deltas, and action results travel here, tagged with the actor_id.

## Phase 1 — Viewport extraction (built)

Communication extracts a centered 9×9 (indices 0–8, actor at local (4,4)). A carried player or agent is centered on the positioned holder. Origin/offset may be negative. Cells outside the world are empty (terrain_id 0). Snapshots carry origin/offset, publisher tag, world_gen, and per-cell watermarks. Viewport-only consumption remains a supported mode.

## Phase 2 — Team map channel (built)

A per-account `team_map` flag decides whether the consumer keeps a local square and joins the team map channel. Flag clear stays on the viewport path. A clear flag with no team omits the account frame.

The system channel carries no actor_id. `PROTO_VIEW_ACCOUNT` (type 20) is sent after HELLO when `team_map` is set, or when the login has a team name. The struct is 8 bytes. `team_map` is 1 when the consumer keeps the square. `team_len` 0 is that 8-byte frame. A team name is `team_len` printable ASCII bytes after the struct, and `nbytes` is 8 plus `team_len`. `team_map` 0 with `team_len` 0 is not sent. A clear flag with no team omits the frame. Types 21 and 22 are unused.

`PROTO_VIEW_MAP_DELTA` (type 23) is a teammate window. It names `world_gen`. The payload is the header, then `proto_view6_window`, then the ops. An op list past `PROTO_DELTA_MAX` is split across further frames of the same type.

`PROTO_VIEW_LEAF_GRID` (type 28) is the scaffold geometry plus the store name, sent once on the first non-zero generation. The struct is 16 bytes. `reserved` is 0. A uint8 length and that many name bytes follow.

`PROTO_VIEW_MAP` (`0x100`) is the client presentation command that opens the scrollable map. It is not a frame type, not an action, and it is not on the wire.

The stitch and the team forward are `communication/docs/architecture/map6.md`.

## Phase 3 — Viewport fan-out (built)

The message process is a pure fan-out bus and the third sibling of simulation and communication when the master's role is `core_daemons=yes`. That role starts the three together. It stores no map and writes no map state.

Two rings exist per game (not per team), created by the master and shared by all teams:
- comm → message
- message → comm

One router thread in the message process owns both rings. Communication has one bus thread. There is no per-team ring.

The slot header is length, type, team_id, and a reserved word. The message process demultiplexes on team_id and delivers a copy only to the other members of that team. The payload begins with `proto_msg_route`. That prefix is ring routing. After it, the bytes are the existing 9×9: the window, 81 cells, the objects, and the compact names. Unreachable subscriber is dropped.

When a login has the `team_map` flag set and is a team member, its communication thread publishes each stitched viewport onto the bus. Other members’ communication threads forward that viewport to the socket as `MAP_DELTA`. Communication keeps no local image. Simulation does not post on these rings.

Accounts with the flag clear ignore map traffic.
Leaving a team (or team deletion) stops the subscription. The consumer square retains what it already stamped. A live session whose team vanishes is forced to disconnect.

A login may belong to at most one team.

Desires, inspect, and chat are a later cut.

## Persistence

flush semantics are unchanged and apply to local belief maps. The message process performs no map I/O.

## Out of scope

Designation-based expiry, hierarchical maps, wrapping, desires/inspect/chat.
