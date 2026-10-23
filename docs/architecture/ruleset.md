# Ruleset contract

Source of truth is `rulesets/ruleset1.h`. This file states the design. It does not redefine `struct sim_ruleset`. There is no ruleset body in this repository.

The simulation daemon is the mechanism. A ruleset is the policy: the map, the physics, time, and the affordances. The framework loads a ruleset, hands it one queued action, and asks which actions an observer may take. Those three calls are the whole policy surface.

## Design

- Keep the interface in protocol. `rulesets/ruleset1.h` is the contract. A ruleset includes it. The server, the client, and the agent do not define a second copy.
- Registration is data-driven and optional. The entry point is the export `sim_ruleset1_export`. A process that wants the ruleset calls that function. There is no constructor and no linker-only table. A build that does not link the library does not register it.
- Hide private state. `load` stores an opaque pointer. Callers pass that pointer to `apply`. They do not read the ruleset's own fields. The dependency arrow points only from the ruleset to protocol records (`proto_action`, `proto_map_chunk`). A protocol header does not include a ruleset.
- Version the contract. `SIM_RULESET_VERSION` is 1. `sim_ruleset.version` carries that value. A caller refuses a different version. The version is the shape of this struct, not the snapshot's ruleset id.
- Each ruleset lives in its own static library. That library exports only its `sim_rulesetN_export` function. ruleset1 exports `sim_ruleset1_export` and no other symbol. ruleset3 exports `sim_ruleset3_export` and no other symbol. ruleset4 exports `sim_ruleset4_export` and no other symbol. ruleset5 exports `sim_ruleset5_export` and no other symbol. `rulesets/ruleset3.h`, `rulesets/ruleset4.h`, and `rulesets/ruleset5.h` each declare that function and include `rulesets/ruleset1.h`. They do not define a second struct.

The same export is what a static link calls today and what a later `dlopen` would resolve. The loader needs that one name.

## Operations

`sim_ruleset1_export` returns the `struct sim_ruleset` for ruleset1. `sim_ruleset3_export`, `sim_ruleset4_export`, and `sim_ruleset5_export` return the same struct shape.

- `version` is `SIM_RULESET_VERSION`.
- `name` is the ruleset's name. It stays in the process. It is not a field on the view snapshot.
- `load` reads `path`, stores private state in `*state`, and writes how many bytes that load produced in `*nbytes`. The return is 0 on success and negative on failure.
- `apply` performs one `proto_action` against that state. It has no status return.
- `legal_actions` is the query. `image` points at the `proto_map_chunk` that begins the map image. The cells and objects follow that header, as in `map.h`. The call writes the action ids that `observer_id` may be offered. On entry `*count` is the capacity of `ids`. On success `*count` is the number written and the return is 0. On failure the return is negative.

There is no second query on this contract.

## View

The snapshot carries a small id, not the name. `proto_view_snapshot.ruleset_id` is that id. 0 means the snapshot names no ruleset. 1 is ruleset1, the ruleset `sim_ruleset1_export` returns. 3 is ruleset3, the ruleset `sim_ruleset3_export` returns. 4 is ruleset4, the ruleset `sim_ruleset4_export` returns. 5 is ruleset5, the ruleset `sim_ruleset5_export` returns. The first snapshot of an observation carries it, and a continued snapshot (`PROTO_VIEW_MORE`) carries the same id. HELLO does not. The records that follow the snapshot header are `proto_map_cell` and `proto_map_object` from `map.h`. Map version 2 adds a flags word on the cell. The object's flags word is the old reserved word. The header also carries `sim_tick`. ruleset1, ruleset3, and ruleset4 store 0. A ruleset5 snapshot appends a name table after the objects.

## ruleset3

ruleset3 is a 10 by 10 grid. `load` accepts a map whose cells are exactly the pairs `(x, y)` for `x` and `y` in 0..9, each pair once. The advertised actions, in order, are W, A, S, and D. W is up (`+y`), A is left (`-x`), S is down (`-y`), and D is right (`+x`). Those ids are 5, 6, 7, and 8 in `queue/queue.h`. ENTER and LEAVE stay off the advertised list. The snapshot id is 3. This repository does not define the body.

## ruleset4

ruleset4 is the same 10 by 10 grid, with the map and player positions kept across a restart. The snapshot id is 4. `legal_actions` offers W, A, S, and D, ids 5, 6, 7, and 8. ENTER and LEAVE stay off that list.

`load` accepts a cells-only map and a sibling object file in the same directory. The map magic is `PROTO_MAP2_MAGIC` (`MAP2`). Its version field is `PROTO_MAP_VERSION` (2). The word after `cell_count` is reserved and zero, and no object array follows the cells. The sibling name replaces a trailing `.map` with `.objects` (`name.map` and `name.objects`). Its magic is `PROTO_OBJ_MAGIC` (`OBJ1`) and its version is `PROTO_OBJ_VERSION` (1): a `proto_object_chunk`, then `object_count` `proto_map_object` records. No new game.conf key names it. `MAP1` is not accepted on this path. The live cache image is still one concatenated image (header, cells, objects), with magic `MAP2`, and the reserved word holds the live object count. Simulation reassembles the two files on load. A valid sibling supplies the objects. The published generation is the greater of the map's `uint64` generation and the object file's `uint32` generation. MySQL is never in the gameplay loop. The logging thread stays the only database holder and stays off this path.

`apply` implements ENTER, LEAVE, and the four moves. LEAVE sets `PROTO_MAP_OBJECT_OFFLINE` on that player object and does not remove or compact it. ENTER, when that player object already exists, clears the flag and leaves the saved coordinates untouched. Otherwise it appends a new object at (0, 0). A move of an offline player does not change the object. Scenery ignores the flag.

Publication is a triple buffer inside the simulation daemon. The world thread writes only Back. Before the delta it copies Front onto Back, outside the seqlock, so Back is the current generation. Publish rotates the pointers (Back becomes Front, Front becomes Flush, Flush becomes Back) and stores the new Front offset in `proto_control_map_slot.front_offset` under the existing seqlock. That critical section is the offset store. It does not grow with the map. One flush thread, when Flush is stable, writes the objects to a temporary sibling, fsyncs, and renames it over the `OBJ1` file. It does not rewrite the `MAP2` cells file. It then clears `PROTO_MAP_DIRTY` and sets `valid_through_unix_ns` on the cache. `front_offset` 0 means the base of the mapping. A crash drops only the Front image that has not been flushed yet.

`PROTO_MAP_MAGIC` stays `MAP1` for ruleset1 and ruleset3. `PROTO_LAYOUT_VERSION` stays 1. The ruleset4 cells file is `MAP2` at `PROTO_MAP_VERSION` 2. This repository does not define the body. `rulesets/ruleset4.h` declares `sim_ruleset4_export`.

## ruleset5

ruleset5 is one 10 by 10 chunk and one world thread. The snapshot id is 5. Entities live in a sparse set inside the simulation daemon. `load`, `apply`, and `legal_actions` are thin adapters over that set. This repository does not define the body. `rulesets/ruleset5.h` declares `sim_ruleset5_export`.

`load` accepts a cells-only map and a sibling entity file. The map magic is `PROTO_MAP5_MAGIC` (`MAP5`). Its version field is `PROTO_MAP5_VERSION` (5). The word after `cell_count` is reserved and zero, and no object array follows the cells. Each cell is `proto_map5_cell`: `x`, `y`, `terrain_id`, `flags`. `terrain_id` 1 is water, 2 is coast, 3 is plains, 4 is forest, and 5 is mountain. The sibling name replaces a trailing `.map` with `.objects`. Its magic is `PROTO_OBJ5_MAGIC` (`OBJ5`) and its version is `PROTO_OBJ5_VERSION` (5). `MAP1` and `MAP2` are not accepted. No new game.conf key names the sibling. The published generation is the greater of the map's `uint64` generation and the object file's `uint32` generation.

An OBJ5 file is a 24-byte `proto_obj5_chunk` (`entity_count` at offset 8, `generation` at offset 12) and then `entity_count` records. Each record prefix is 12 bytes: `uint64 object_id`, `uint16 comp_count`, `uint16 reserved`, then `comp_count` components with no gap. `sizeof(proto_obj5_entity)` is not that prefix, because natural alignment pads the struct. A component is `uint16 type`, `uint16 size`, then `size` payload bytes. `size` is rounded up to a multiple of 4. The types are position (1, two `int32`), kind (2, `uint32 designation_id`), name (3, `uint16` length then that many bytes), quantity (4, `int32`), capacity (5, `int32`), and inventory (6, `uint32` count then that many `uint64` ids).

The simulation owns the entities. A published player id is `PROTO_PLAYER_OBJECT_BASE` plus the account. Contained items have no position and are omitted from the object list. The live cache is one concatenated image, magic `MAP5`, version 5. The reserved word holds the live count of objects that have a position. After `PROTO_MAP5_OBJECT_CAP` object slots, a trailer holds `sim_tick`, a component summary (`proto_map5_pub`), and the tick's `proto_map5_result` records. Communication still copies that image from `front_offset` under the seqlock.

`apply` looks up the actor's entity. W, A, S, and D compute the destination cell. A destination whose `terrain_id` is 1 or 5, or a destination that is not a cell, is rejected: the position stays, and the result code is `PROTO_RESULT_REJECTED`. The detail word is the terrain id, or 0 when the destination is not a cell. HARVEST (`PROTO_ACTION_HARVEST`, id 9) and DEPOSIT (`PROTO_ACTION_DEPOSIT`, id 10) are entity-targeted (`target_id`). Harvest requires a deer (kind 10) on the actor's cell with quantity above 0 and room in the actor's inventory. It decreases that quantity by one, creates a contained item with no position, and appends the item id to the inventory. Quantity 0 removes the deer's position, so the next snapshot omits it. Deposit requires a hall (kind 20) on the actor's cell, an inventory item, and room under the hall's capacity. It moves one item into the hall's inventory and adds that item's quantity to the hall. ENTER creates the player entity on the first walkable cell. LEAVE destroys that entity and the items it still holds. Each applied action appends a result code. After every action queued for the tick has been applied, the world thread bumps `sim_tick`, runs the trivial systems, and only then bumps `generation` and publishes.

`legal_actions` always offers W, A, S, and D, in that order. It also offers harvest when harvest would succeed for the observer, and deposit when deposit would succeed. ENTER and LEAVE stay off that list.

`PROTO_MAP_MAGIC` stays `MAP1`. `PROTO_MAP2_MAGIC` stays the ruleset4 cells file. `PROTO_LAYOUT_VERSION` stays 1.

## Out of scope

- A ruleset body. This repository does not define `load`, `apply`, or `legal_actions`.
- The daemon that calls the export. That program is the server repository.
- Table schema and `event_kind`.
