# MAP6

Immediate map cut (ruleset6). Builds on existing snapshot and delta machinery.

## World and window

- World grows to 100×100.
- Every snapshot is a centered 9×9 (entity at local 4,4).
- Chunked with the existing PROTO_VIEW_MORE flag. A multi-chunk view keeps MORE set until the final frame. Receiver does not treat the map complete until the flag clears.

## Snapshot header additions

- origin / offset (world coordinates of the local 0,0 of this window)
- publisher tag (0 = own live window; positive = other actor or teammate id; flag/high bit for base-map chunk)
- geometry id (coordinate system / map layout)
- per-cell generation watermark (sim_tick or local sequence written with the cell)

Lone player or singleton agent is the degenerate case of a single publisher. The same snapshot format and consumer merge path accept additional publishers later (family actors, teammate views).

## Belief maps (server-side source of truth)

What an observer has seen is stored server-side and is authoritative:

- `/home/gamed/<gamename>/players/<playername>/<mapname>.str`
- `/home/gamed/<gamename>/agents/<agentname>/<mapname>.str`
- `/home/gamed/<gamename>/families/<familyname>/<mapname>.str`

The `families/` path is a leftover name. STR, MAP, and OBJ still store family fields, and ruleset5 writes `family_id` 0. Leave those fields. The MAP6 pass is what removes them. Do not strip them in a ruleset5 edit.
- `/home/gamed/<gamename>/teams/<teamname>/<mapname>.str` (message-host, later cut)

These start empty/sparse and are filled by the same 9×9s (or deltas) that are sent on the wire. Communication threads merge into the per-observer maps; the message-host merges into team maps.

Client and agent C-layer local copies are non-authoritative caches only (performance or offline viewing). On login the server-side belief map is the one loaded when it exists.

## Persistence (`flush`)

`flush` is the persistence switch. The name is unchanged.

- `flush=off`: simulation store is read once at startup and never written. No flush threads exist anywhere. Belief maps and any client/agent caches live only in RAM and disappear when the connection or game ends.
- `flush=on`: flush threads write the authoritative simulation map and all belief maps to their backing-store paths. Client/agent caches may also be written but remain non-authoritative.

## Deltas

A delta still names base_world_version. It applies only inside the geometry the receiver holds. A mismatch requests a full snapshot.

## Out of scope for this cut

- Message-host process, team tables, desire/intent routing.
- Designation-based expiry of remembered objects (future; per-cell watermark supplies the data).
- Map hierarchy and simulation subdivisions.
- Geometry changes other than the header id (hex, spherical, etc. appear as distinct maps).
