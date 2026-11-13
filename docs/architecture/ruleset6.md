# Ruleset 6 + STR6

The live policy is `ruleset/docs/architecture/ruleset6.md`. Phase 1 (centered 9×9) is what communication sends now. Phase 2 and Phase 3 below are not yet built.

## Store format

STR6 (magic STR6, version 1):
- Section 1: MAP6 cells
- Section 2: OBJ6 entities

MAP6 header (40 bytes) adds `world_gen` (constant world-instance identity).
MAP6 cell is 24 bytes: x, y, terrain_id, flags, watermark (sim_tick of last write).
OBJ6 reuses the OBJ5 component model unchanged.

terrain_id 0 is reserved for belief maps and means “never observed.” World stores never use it.

## Channels

- System channel: caste-wide or login-wide resources not bound to any actor_id. The initial belief-map load and later refresh requests travel here.
- Actor channel: per-entity traffic. Viewport snapshots, deltas, and action results travel here, tagged with the actor_id.

## Phase 1 — Viewport extraction (built)

Communication extracts a centered 9×9 (indices 0–8, actor at local (4,4)). Origin/offset may be negative. Cells outside the world are empty (terrain_id 0). Snapshots carry origin/offset, publisher tag, world_gen, and per-cell watermarks. Viewport-only consumption remains a supported mode.

## Phase 2 — Local belief maps (not built)

Communication owns one authoritative MAP6 belief map per player and per instantiated caste, inside the communication thread.
Paths use the persisted display name and root_store_location:
- comm/players/<display_name>/<mapname>.str
- comm/agents/<stored-display-name>/<mapname>.str

On first connection the thread allocates an empty map (terrain_id 0). flush=on loads or writes the file; flush=off keeps it RAM-only.
A per-account belief_map flag (historian) decides whether the map is allocated. Flag clear → viewport only.
Initial load and refreshes are system-channel chunked snapshots/deltas (world_gen + highest watermark). Client and agent hold only caches and request them on demand.
PROTO_VIEW_MAP is the client command that opens the scrollable map view.

## Phase 3 — Message pub/sub (not built)

The message process is a pure fan-out bus. It stores no map and writes no map state.
When a login has the belief_map flag set and is a team member, its communication thread publishes each viewport after merging it locally. Other members’ communication threads receive the viewport and merge it into their own local belief maps.
Accounts with the flag clear may still use the bus for non-map traffic (desires, inspect, team chat) but neither publish nor receive map updates.
Leaving a team stops the subscription; the local belief map retains everything already merged.

## Persistence

flush semantics are unchanged and apply to local belief maps. The message process performs no map I/O.

## Out of scope

Designation-based expiry, hierarchical maps, wrapping.
