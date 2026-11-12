# Ruleset 6 + STR6

The live policy is `ruleset/docs/architecture/ruleset6.md`. Phase 1, the centered 9×9, is what communication sends now (`communication/docs/architecture/map6.md`). Phase 2 is that same communication note. Phase 3 below is not built. Its channel sentences are not copied elsewhere, so they stay in this note.

## Store format

STR6 (magic STR6, version 1):
- Section 1: MAP6 cells
- Section 2: OBJ6 entities

MAP6 header (40 bytes) adds `world_gen` (constant world-instance identity).
MAP6 cell is 24 bytes: x, y, terrain_id, flags, watermark (sim_tick of last write).

OBJ6 header is 24 bytes: magic `OBJ6`, version 1, `entity_count` at offset 8, `generation` (`uint32`) at offset 12. The on-disk entity prefix is 12 bytes: `uint64 object_id`, `uint16 comp_count`, `uint16 reserved`. The C struct is `proto_obj5_entity`. `sizeof` that struct is not the stride, because the `uint64` adds tail padding. `PROTO_OBJ5_ENTITY_BYTES` is 12. Components follow with no gap. Each is `uint16 type`, `uint16 size`, then `size` payload bytes. Writers round `size` up to a multiple of 4 and zero the pad.

- position (1): two `int32`, size 8
- kind (2): `uint32 designation_id`, size 4
- name (3): `uint16` length, then that many bytes, pad through `size`. Length is at most `PROTO_MAP5_NAME_MAX` (32)
- quantity (4): `int32`, size 4
- capacity (5): `int32`, size 4
- inventory (6): `uint32` count, then that many `uint64` ids. Size is 4 plus 8 times the count
- account (7): one `uint64`, size 8
- vitals (8): four `uint8` (health, thirst, hunger, reserved), size 4
- identity (9): 56 bytes. `kind`, `singleton`, `caste_len`, `caste_id`, `family_id`, `actor_id`, `caste[32]`

What those records mean on a body is `ruleset/docs/architecture/ruleset6.md`.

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
A player client receives one viewport. An agent receives one viewport per `actor_id` it controls.

## Phase 2 — Local belief maps

Not built. Communication owns this cut. The directories and the load are `communication/docs/architecture/map6.md`: `comm/players` and `comm/agents`. This repository does not name another path.

## Phase 3 — Message process and shared belief map

New process in the message repository, sibling to simulation and communication, spawned by the master.
Owns the shared team belief map.
Membership (by login) is read at login; a change requires re-login.
A type-2 agent login on a team places every instantiated caste under that login on the same team.
When the login is on a team, belief-map responses come from the shared map and communication enqueues the viewport to the team queue after writing the local map.
Message-service team thread is the sole writer of the shared map (same flush semantics).
Message bus carries desires, reports, inspect traffic.

## Persistence

World flush is `ruleset/docs/architecture/ruleset6.md`. `0` is off, `1` is on, and `objects` is not accepted. The same switch is the intended flush for local belief maps and the shared team map once those phases exist. Off reads once and does not write. On flushes on write where there is a single writer.

## Out of scope

Designation-based expiry, hierarchical or multi-region maps, wrapping.
