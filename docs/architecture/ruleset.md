# Ruleset contract

Source of truth is `rulesets/ruleset_contract.h`. This file states the design. It does not redefine `struct sim_ruleset`. There is no ruleset body in this repository.

The simulation daemon is the mechanism. A ruleset is the policy: the map, the physics, time, and the affordances. The framework loads a ruleset, hands it one queued action, and asks which actions an observer may take. Those three calls are the whole policy surface.

## Design

- Keep the interface in protocol. `rulesets/ruleset_contract.h` is the contract. A ruleset includes it. The server, the client, and the agent do not define a second copy.
- Registration is data-driven and optional. The entry point is `sim_rulesetN_export`. The live name is `ruleset6` (`sim_ruleset6_export`). A process that wants a ruleset calls that function. There is no constructor and no linker-only table. A build that does not link the library does not register it. A later ruleset is another export beside that call.
- Hide private state. `load` stores an opaque pointer. Callers pass that pointer to `apply`. They do not read the ruleset's own fields. The dependency arrow points only from the ruleset to protocol records (`proto_action`, `proto_map_chunk`). A protocol header does not include a ruleset.
- Version the contract. `SIM_RULESET_VERSION` is 3. `sim_ruleset.version` carries that value. A caller refuses a different version. The version is the shape of this struct, not the snapshot's ruleset id.
- Each ruleset lives in its own static library. That library exports only its `sim_rulesetN_export` function. `rulesets/ruleset6.h` declares `sim_ruleset6_export` and includes `rulesets/ruleset_contract.h`. The header does not define a second struct. A later ruleset adds its own header and its own export.

The same export is what a static link calls today and what a later `dlopen` would resolve. The loader needs that one name.

## Operations

`sim_ruleset6_export` returns the live `struct sim_ruleset`. Any other name is refused. The fields stay this shape for a later export.

- `version` is `SIM_RULESET_VERSION`.
- `name` is the ruleset's name. It stays in the process. It is not a field on the view snapshot.
- `load` reads `path`, stores private state in `*state`, and writes how many bytes that load produced in `*nbytes`. The return is 0 on success and negative on failure.
- `apply` performs one `proto_action` against that state. It has no status return.
- `legal_actions` is the query. `image` points at the `proto_map_chunk` that begins the map image. The cells and objects follow that header, as in `map.h`. The call writes the action ids that `observer_id` may be offered. On entry `*count` is the capacity of `ids`. On success `*count` is the number written and the return is 0. On failure the return is negative. Ruleset 6 casts this pointer to `struct proto_map6_chunk *`. MAP6 `cell_count` is at offset 28. A caller must not read that field through `proto_map_chunk` for a Ruleset 6 image.
- `set_persist` records the `flush` key. `0` is off. `1` is on. The simulation calls it once at startup, before load. The value `objects` is not accepted.
- `save` runs on the world thread. It copies the cells and the entities into one new store buffer. Ruleset 6 writes one STR6 file. `*bytes` is NULL when persist is off, or when nothing has changed since the last successful copy. The caller owns a non-NULL buffer. The return is 0 on success and negative on failure.
- `save_result` runs after that write. `ok` is 0 when the write failed, and the ruleset keeps the cells and the entities dirty so the next `save` tries the whole file again.

There is no second query on this contract.

## Generate

`generate` is on `struct sim_ruleset`. It does not read or write the live world. `seed` and `leaf_index` feed the hash. `paint` is 100 bytes, one per coarse cell, row-major, or NULL. A byte of 0 is unpainted. Bytes 1 through 5 are water, desert, plains, forest, and mountain. Terrain 2 is desert. The macro remains `PROTO_TERRAIN_COAST`. NULL `paint` is the noise fill. Each of `north`, `east`, `south`, and `west` is 200 terrain bytes or NULL. The function returns 0 and a STR6 buffer the caller frees. A bad argument returns negative and leaves the buffer NULL.

`map_creator` calls it to write a leaf file. Simulation does not call it yet. The background fill is `simulation/docs/architecture/simulation-daemon.md`. The fill rules are `ruleset/docs/architecture/map6.md`. A file that exists is loaded and is not generated again.

## View

The snapshot carries a small id, not the name. `proto_view_snapshot.ruleset_id` is that id. 0 means the snapshot names no ruleset. 6 is ruleset6, the ruleset `sim_ruleset6_export` returns. The first snapshot of an observation carries it, and a continued snapshot (`PROTO_VIEW_MORE`) carries the same id. HELLO does not.

A ruleset 6 snapshot follows the header with `proto_view6_window` (origin, publisher, `world_gen`) and then 81 `proto_map6_cell` records. Cells are world coordinates. Terrain 0 and watermark 0 mark a cell outside the map. The objects, the name table, the affordance sets, and the cargo section that follow are `docs/architecture/map6.md`. The window layout is `view/view.h`.

A ruleset6 object is 40 bytes. `agent_mark` 0 means the vital bytes and `actor_id` are absent. The component records are the OBJ6 prefix (`proto_obj6_entity`, `PROTO_OBJ6_ENTITY_BYTES`) and `PROTO_COMP_*` types. Types 8 (`PROTO_COMP_VITALS`) and 9 (`PROTO_COMP_IDENTITY`) travel together. A hall, an item, and a corpse omit both. The header also carries `sim_tick`. The name table, the affordance sets, and that account's cargo follow the objects. The trailer symbols are `proto_map6_*`. The component list and the cache trailer are `docs/architecture/ruleset6.md` and `docs/architecture/map6.md`.

## ruleset6

Ruleset 6 is the only store and the floor. The simulation calls `sim_ruleset6_export` when `ruleset_name` is `ruleset6`. Any other name is refused. A later ruleset is another export beside that call, another archive, another presentation, and another readout. Id 6 is that export. Id 0 names no ruleset.

The file is one STR6. The published cache is a MAP6 header plus the `proto_map6_*` trailer. `PROTO_LAYOUT_VERSION` stays 1. Predicates, harvest, deposit, and flush are `ruleset/docs/architecture/ruleset6.md`.

## Out of scope

- A ruleset body. This repository does not define `load`, `apply`, or `legal_actions`.
- The daemon that calls the export. That program is the server repository.
- Table schema and `event_kind`.
