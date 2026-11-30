# MAP6

Frame bytes for the ruleset 6 store and the wire window. Policy is `ruleset/docs/architecture/ruleset6.md`. What a session sends is `communication/docs/architecture/map6.md`.

## World and window

`PROTO_MAP6_SIDE_MAX` is 200. `PROTO_MAP6_CELL_CAP` is 40000. A larger side fails the ruleset load. The prepared test world is 200×200.

The memfd image is the whole world: `proto_map6_chunk` (40 bytes), then `cell_count` cells of 24 bytes, then `PROTO_MAP6_OBJECT_CAP` (512) `proto_map_object` slots, then `proto_map6_tail`, `proto_map6_pub` records, `proto_map6_result` records, one `proto_map6_affords` block, one `proto_map6_cargos` block, and one `proto_map6_publish`. `cell_count` is at offset 28. `proto_map_chunk.cell_count` is at offset 20. Do not read one through the other header. In the file, the word after `cell_count` is `objects_reserved` and is 0. The live cache reuses that word as the positioned-object count. `world_gen` is at offset 16 and a tick does not change it. A cell watermark is the `sim_tick` of the last write. Terrain 0 is not used in a world store. The affordance block, the cargo block, and the result records are not in the STR6 file.

The wire snapshot is not that image. After `proto_view_snapshot` comes `proto_view6_window` (32 bytes: origin, publisher, `world_gen`). There is no geometry-id field. Then 81 `proto_map6_cell` records (`PROTO_VIEW6_SIDE` 9, center 4). Origin is the world coordinate of local (0,0) and may be negative. A cell outside the map is terrain 0 and watermark 0. Publisher is 0 for a player and the actor id for an agent body. A carried player or agent is centered on the positioned holder. Then `object_count` `proto_map_object` records (40 bytes each). Then the name table (`proto_view_names`, then each name). Then the affordance sets. The wire omits another actor's entire DEPOSIT, KICK, DESTROY, CREATE, MODIFY_TERRAIN, PAUSE, UNPAUSE, TRACE_MODE, and TRACE_TARGET action. The owning account still receives its own deposit targets. Then that account's cargo section. The cache publishes that carried body at the holder's cell with `PROTO_OBJECT_CARRIED`. The wire object list and the name table omit it. Other contained items stay out of both. `PROTO_VIEW_MORE` stays set until the final frame of a multi-chunk view. The receiver does not treat the map complete until the flag clears. The record sizes are `docs/architecture/view-schema.md`.

A lone player or a singleton agent is one publisher. The same window can name another publisher later. That merge is not built.

## Belief maps

Built. Communication writes one local belief map per login. The flag, the file, and the merge are `communication/docs/architecture/map6.md`. The client and the agent receive image bytes and never a path. There is no `families/` directory.

Team fan-out of viewports is built. It is `message/docs/architecture/team-maps.md`. The message process stores no map.

`family_id` is still on the identity record and is written 0. It is not a family, and this cut does not remove the field.

## Persistence (`flush`)

World flush is `ruleset/docs/architecture/ruleset6.md`. `0` is off, `1` is on, and `objects` is not accepted. Off reads the store once. On writes that store from the simulation flush thread. Belief-map flush is `communication/docs/architecture/map6.md`. `flush=on` writes that login's file. `flush=off`, or a missing key, keeps the image in RAM. Communication is the only writer. The message process performs no map I/O.

## Deltas

A delta still names base_world_version. It applies only inside the geometry the receiver holds. A mismatch requests a full snapshot.

## Scaffold (unbuilt)

A later process shares one scaffold memfd of Ruleset 6 leaves and one queue-slab memfd. Each leaf image is the MAP6 cache this note already defines, side 200. The wire snapshot stays the 9×9 above. Layout, descriptors, and the leaf index are `docs/architecture/scaffold.md`. Belief files per seen leaf are `communication/docs/architecture/map6.md`.

## Out of scope for this cut

- Desire and intent routing. Team viewport fan-out is `message/docs/architecture/team-maps.md`.
- Designation-based expiry of remembered objects (future; per-cell watermark supplies the data).
- Geometry changes other than the header id (hex, spherical, etc. appear as distinct maps). The scaffold phase still stores MAP6 rectangles.
