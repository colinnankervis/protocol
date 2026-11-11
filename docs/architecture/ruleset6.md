# Ruleset 6 + STR6

Ruleset 5 is frozen. All new development is Ruleset 6, which uses the STR6 store (MAP6 cells + OBJ6 entities). Every Ruleset 5 behavior, component, action, affordance, and the existing per-actor_id view slicing is carried forward. The increment exists so new actions and simulation functions can be added without touching the frozen ruleset.

## Store format

STR6 (magic STR6, version 1):
- Section 1: MAP6 cells
- Section 2: OBJ6 entities

MAP6 header (40 bytes) adds `world_gen` (constant world-instance identity).
MAP6 cell is 24 bytes: x, y, terrain_id, flags, watermark (sim_tick of last write).
OBJ6 reuses the OBJ5 component model unchanged (POSITION, KIND, NAME, QUANTITY, CAPACITY, INVENTORY, ACCOUNT, VITALS, IDENTITY).

terrain_id 0 is reserved for belief maps and means “never observed.” World stores never use it.

## Channels

- System channel: caste-wide or login-wide resources that are not bound to any actor_id. The initial belief-map load (and any future caste-wide control) travels here.
- Actor channel: per-entity traffic. Viewport snapshots, deltas, action results, and later per-body messages travel here, always tagged with the actor_id.

## Phase 1 — Viewport extraction

World map grows (test size 200×200) and lives only in simulation.
Communication extracts a centered 9×9 viewport (indices 0–8, actor at local (4,4)) from the published world image and places it in the existing per-actor bundle entry.
Snapshots and deltas describe only that viewport and carry:
- origin/offset (world coordinate of local (0,0); may be negative)
- publisher tag (0 for a player; actor_id for an agent body)
- world_gen
- per-cell watermarks

Any viewport cell whose world coordinate lies outside the map is emitted empty (terrain_id 0). The map does not wrap.
PROTO_VIEW_MORE is used for multi-chunk replies.
Player client receives one viewport; an agent receives one per actor_id it controls (Ruleset 5 slicing carried forward).

## Phase 2 — Local belief maps

One sparse MAP6 belief map per player and per instantiated caste (caste.id).
Paths (using the persisted display name):
- /home/gamed/<gamename>/comm/players/<display_name>/<mapname>.str
- /home/gamed/<gamename>/comm/agents/<stored-display-name>/<mapname>.str

<mapname> comes from the root_store_location key in <gamename>.conf.

On first connection communication creates the in-memory map (all terrain_id 0). If flush=on and the file is absent it writes the empty file immediately; if the file exists it loads it.
Initial load is a system-channel request (no actor_id) answered by chunked snapshots (PROTO_VIEW_MORE until final). Client reports to stdout/stderr; agent writes success to agent_log.
Thereafter every viewport is merged into the belief map by the communication thread (sole writer) and sent on the actor channel.
Client presentation and agent readout keep only an in-memory copy; they never flush.
Belief-map deltas name both world_gen and the highest watermark the receiver holds; mismatch falls back to chunked full.

Empty team and team_member tables are created. “Is on team?” returns false. Placeholder shared-map descriptor and enqueue hook exist but are unreachable.

## Phase 3 — Message process and shared belief map

New process in the message repository, sibling to simulation and communication, spawned by the master.
Owns the shared team belief map.
Membership (by login) is read at login; a change requires re-login.
A type-2 agent login on a team places every instantiated caste under that login on the same team.
When the login is on a team, belief-map responses come from the shared map and communication enqueues the viewport to the team queue after writing the local map.
Message-service team thread is the sole writer of the shared map (same flush semantics).
Message bus carries desires, reports, inspect traffic.

## Persistence

flush=on/off is unchanged from Ruleset 5 and applies uniformly to the world store, local belief maps, and the shared team map.
flush=off: read once, no writes.
flush=on: flush on write (double-buffer where there is a single writer).

## Out of scope

Designation-based expiry, hierarchical or multi-region maps, wrapping.
