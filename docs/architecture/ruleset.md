# Ruleset contract

Source of truth is `rulesets/ruleset_contract.h`. This file states the design. It does not redefine `struct sim_ruleset`. There is no ruleset body in this repository.

The simulation daemon is the mechanism. A ruleset is the policy: the map, the physics, time, and the affordances. The framework loads a ruleset, hands it one queued action, and asks which actions an observer may take. Those three calls are the whole policy surface.

## Design

- Keep the interface in protocol. `rulesets/ruleset_contract.h` is the contract. A ruleset includes it. The server, the client, and the agent do not define a second copy.
- Registration is data-driven and optional. The entry point is the export `sim_ruleset5_export`. A process that wants the ruleset calls that function. There is no constructor and no linker-only table. A build that does not link the library does not register it.
- Hide private state. `load` stores an opaque pointer. Callers pass that pointer to `apply`. They do not read the ruleset's own fields. The dependency arrow points only from the ruleset to protocol records (`proto_action`, `proto_map_chunk`). A protocol header does not include a ruleset.
- Version the contract. `SIM_RULESET_VERSION` is 1. `sim_ruleset.version` carries that value. A caller refuses a different version. The version is the shape of this struct, not the snapshot's ruleset id.
- Each ruleset lives in its own static library. That library exports only its `sim_rulesetN_export` function. ruleset5 exports `sim_ruleset5_export` and no other symbol. `rulesets/ruleset5.h` declares that function and includes `rulesets/ruleset_contract.h`. It does not define a second struct.

The same export is what a static link calls today and what a later `dlopen` would resolve. The loader needs that one name.

## Operations

`sim_ruleset5_export` returns the `struct sim_ruleset` for ruleset5.

- `version` is `SIM_RULESET_VERSION`.
- `name` is the ruleset's name. It stays in the process. It is not a field on the view snapshot.
- `load` reads `path`, stores private state in `*state`, and writes how many bytes that load produced in `*nbytes`. The return is 0 on success and negative on failure.
- `apply` performs one `proto_action` against that state. It has no status return.
- `legal_actions` is the query. `image` points at the `proto_map_chunk` that begins the map image. The cells and objects follow that header, as in `map.h`. The call writes the action ids that `observer_id` may be offered. On entry `*count` is the capacity of `ids`. On success `*count` is the number written and the return is 0. On failure the return is negative.
- `set_persist` records the `flush` key. `0` is off. `1` is objects. `2` is on. The simulation calls it once at startup, before load.
- `save` runs on the world thread. It copies the entity set into a new buffer. `*bytes` is NULL when nothing has changed since the last successful copy. The caller owns a non-NULL buffer. The return is 0 on success and negative on failure.
- `save_result` runs after the entity-file write. `ok` is 0 when the write failed, and the ruleset keeps the set dirty so the next `save` tries again.
- `save_map` runs on the world thread. It copies the cells into a new MAP5 buffer. `*bytes` is NULL when the mode is not on, or when no cell has changed. The caller owns a non-NULL buffer.
- `save_map_result` runs after the cells-file write. `ok` is 0 when that write failed.

There is no second query on this contract.

## View

The snapshot carries a small id, not the name. `proto_view_snapshot.ruleset_id` is that id. 0 means the snapshot names no ruleset. 5 is ruleset5, the ruleset `sim_ruleset5_export` returns. The first snapshot of an observation carries it, and a continued snapshot (`PROTO_VIEW_MORE`) carries the same id. HELLO does not. The records that follow the snapshot header are `proto_map_cell` and `proto_map_object` from `map.h`. A cell has a flags word. The object's flags word is the old reserved word. The header also carries `sim_tick`. A ruleset5 snapshot appends a name table after the objects, then the affordance sets.

## ruleset5

ruleset5 is one 10 by 10 chunk and one world thread. The snapshot id is 5. Entities live in a sparse set inside the simulation daemon. `load`, `apply`, and `legal_actions` are thin adapters over that set. This repository does not define the body. `rulesets/ruleset5.h` declares `sim_ruleset5_export`.

`load` accepts a cells-only map and a sibling entity file. The map magic is `PROTO_MAP5_MAGIC` (`MAP5`). Its version field is `PROTO_MAP5_VERSION` (5). The word after `cell_count` is reserved and zero, and no object array follows the cells. Each cell is `proto_map5_cell`: `x`, `y`, `terrain_id`, `flags`. `terrain_id` 1 is water, 2 is coast, 3 is plains, 4 is forest, and 5 is mountain. The sibling name replaces a trailing `.map` with `.objects`. Its magic is `PROTO_OBJ5_MAGIC` (`OBJ5`) and its version is `PROTO_OBJ5_VERSION` (5). `MAP1` and `MAP2` are not accepted. No new game.conf key names the sibling. The published generation is the greater of the map's `uint64` generation and the object file's `uint32` generation.

An OBJ5 file is a 24-byte `proto_obj5_chunk` (`entity_count` at offset 8, `generation` at offset 12) and then `entity_count` records. Each record prefix is 12 bytes: `uint64 object_id`, `uint16 comp_count`, `uint16 reserved`, then `comp_count` components with no gap. `sizeof(proto_obj5_entity)` is not that prefix, because natural alignment pads the struct. A component is `uint16 type`, `uint16 size`, then `size` payload bytes. `size` is rounded up to a multiple of 4. The types are position (1, two `int32`), kind (2, `uint32 designation_id`), name (3, `uint16` length then that many bytes), quantity (4, `int32`), capacity (5, `int32`), inventory (6, `uint32` count then that many `uint64` ids), and account (7, one `uint64`). The account component is the login account. Load puts that entity in the account table. Kind stays the designation.

The simulation owns the entities. A published player id is `PROTO_PLAYER_OBJECT_BASE` plus the account. Contained items have no position and are omitted from the object list. The live cache is one concatenated image, magic `MAP5`, version 5. The reserved word holds the live count of objects that have a position. After `PROTO_MAP5_OBJECT_CAP` object slots, a trailer holds `sim_tick`, a component summary (`proto_map5_pub`), the tick's `proto_map5_result` records, and one fixed `proto_map5_affords` block. That block is a derived cache of actions that looked legal when it was rebuilt. It is not part of the MAP5 or OBJ5 file. Communication still copies the image from `front_offset` under the seqlock and only reads the block.

`apply` looks up the actor's entity. W, A, S, and D compute the destination cell. One predicate decides whether that cell looks enterable: the cell exists, its `terrain_id` is not 1 or 5, and no other entity with a position stands on it. The affordance map is rebuilt from the registered predicates at the end of the tick, after the queued actions, and before `generation` is published. A movement callback does not repeat the predicate. It checks that the destination is still in the published map. If it is not, the result is `PROTO_RESULT_NOT_AFFORDED` and the position stays. If it is, the same predicate runs, and a failure keeps the position and returns that predicate's code. HARVEST (`PROTO_ACTION_HARVEST`, id 9) and DEPOSIT (`PROTO_ACTION_DEPOSIT`, id 10) are registered predicates. A target record stores that entity's id and its cell. Range is Chebyshev distance at most 1: the actor's cell and the eight neighbors. Harvest requires a positioned deer (kind 10) in that range, quantity above 0, and room in the actor's inventory. It decreases that quantity by one and appends a contained meat item (kind 11, name `meat`, quantity 1, no position). Quantity 0 leaves the deer where it is, so the next snapshot still includes it. Deposit requires a positioned hall (kind 20) in that range, a carried item, remaining hall capacity, and a free slot in the hall's inventory. It moves one item into the hall and adds that item's quantity to the hall. The callback checks that this entity is still in the published set. Absence returns `PROTO_RESULT_NOT_AFFORDED` and changes nothing. Presence runs the same predicate. A miss returns that code (`NO_TARGET`, `OUT_OF_RANGE`, `EMPTY`, or `FULL`) and changes nothing. ENTER creates the player entity on the first enterable cell and stores the account component. A second ENTER for that account leaves the entity where it is. With flush off, LEAVE destroys that entity and the items it still holds. With flush on, LEAVE keeps the entity, its position, its inventory, and its account component. Each applied action appends a result code. A position, quantity, or inventory change marks the affordance cache dirty. The rebuild clears that flag. An entity change marks the store dirty. After every action queued for the tick has been applied, the world thread bumps `sim_tick`, rebuilds the affordance map, and only then bumps `generation` and publishes.

Publication is a triple buffer. The world thread writes only Back. Before the tick it copies Front onto Back, outside the seqlock. Publish rotates the pointers and stores the new Front offset in `front_offset` under the seqlock. `front_offset` 0 is the base. `nbytes` is one copy. `flush=off`, and a missing `flush` key, do not start that thread and do not write either file. `flush=objects` copies the entity set on the world thread, and the flush thread writes those bytes to a temporary sibling, fsyncs, and renames it over the OBJ5 file. The cells file stays as loaded. `flush=on` does that and, on a tick that changed a cell, writes the MAP5 cells file the same way. A tick that changed both files writes them as one pair: the live files are renamed aside, a marker is planted, both temps are renamed into place, and the marker is removed. While the marker remains, load reads the aside files. The affordance block and the result records are not in either file. A crash drops a change that has not been flushed. MySQL is not on this path.

`legal_actions` reads the published affordance block. It returns the action ids that have at least one target for that observer, in registration order. A movement id is present only for a cell the predicate accepted. An observer with no row gets an empty list. ENTER and LEAVE stay off that list. Harvest is present when its predicate accepted the deer. Deposit is present when its predicate accepted the hall. Those predicates do not change the block layout or the publish walk. The block stores no paths and no intentions.

`PROTO_MAP_MAGIC` stays `MAP1`. `PROTO_MAP2_MAGIC` stays `MAP2`. ruleset5 accepts neither. `PROTO_LAYOUT_VERSION` stays 1.

## Out of scope

- A ruleset body. This repository does not define `load`, `apply`, or `legal_actions`.
- The daemon that calls the export. That program is the server repository.
- Table schema and `event_kind`.
