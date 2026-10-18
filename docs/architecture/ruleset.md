# Ruleset contract

Source of truth is `rulesets/ruleset1.h`. This file states the design. It does not redefine `struct sim_ruleset`. There is no ruleset body in this repository.

The simulation daemon is the mechanism. A ruleset is the policy: the map, the physics, time, and the affordances. The framework loads a ruleset, hands it one queued action, and asks which actions an observer may take. Those three calls are the whole policy surface.

## Design

- Keep the interface in protocol. `rulesets/ruleset1.h` is the contract. A ruleset includes it. The server, the client, and the agent do not define a second copy.
- Registration is data-driven and optional. The entry point is the export `sim_ruleset1_export`. A process that wants the ruleset calls that function. There is no constructor and no linker-only table. A build that does not link the library does not register it.
- Hide private state. `load` stores an opaque pointer. Callers pass that pointer to `apply`. They do not read the ruleset's own fields. The dependency arrow points only from the ruleset to protocol records (`proto_action`, `proto_map_chunk`). A protocol header does not include a ruleset.
- Version the contract. `SIM_RULESET_VERSION` is 1. `sim_ruleset.version` carries that value. A caller refuses a different version. The version is the shape of this struct, not the snapshot's ruleset id.
- Each ruleset lives in its own static library. That library exports only its `sim_rulesetN_export` function. ruleset1 exports `sim_ruleset1_export` and no other symbol. ruleset3 exports `sim_ruleset3_export` and no other symbol. `rulesets/ruleset3.h` declares that function and includes `rulesets/ruleset1.h`. It does not define a second struct.

The same export is what a static link calls today and what a later `dlopen` would resolve. The loader needs that one name.

## Operations

`sim_ruleset1_export` returns the `struct sim_ruleset` for ruleset1. `sim_ruleset3_export` returns the same struct shape for ruleset3.

- `version` is `SIM_RULESET_VERSION`.
- `name` is the ruleset's name. It stays in the process. It is not a field on the view snapshot.
- `load` reads `path`, stores private state in `*state`, and writes how many bytes that load produced in `*nbytes`. The return is 0 on success and negative on failure.
- `apply` performs one `proto_action` against that state. It has no status return.
- `legal_actions` is the query. `image` points at the `proto_map_chunk` that begins the map image. The cells and objects follow that header, as in `map.h`. The call writes the action ids that `observer_id` may be offered. On entry `*count` is the capacity of `ids`. On success `*count` is the number written and the return is 0. On failure the return is negative.

There is no second query on this contract.

## View

The snapshot carries a small id, not the name. `proto_view_snapshot.ruleset_id` is that id. 0 means the snapshot names no ruleset. 1 is ruleset1, the ruleset `sim_ruleset1_export` returns. 3 is ruleset3, the ruleset `sim_ruleset3_export` returns. The first snapshot of an observation carries it, and a continued snapshot (`PROTO_VIEW_MORE`) carries the same id. HELLO does not. The `proto_map_cell` and `proto_map_object` records that follow the snapshot header are unchanged.

## ruleset3

ruleset3 is a 10 by 10 grid. `load` accepts a map whose cells are exactly the pairs `(x, y)` for `x` and `y` in 0..9, each pair once. The advertised actions, in order, are W, A, S, and D. W is up (`+y`), A is left (`-x`), S is down (`-y`), and D is right (`+x`). Those ids are 5, 6, 7, and 8 in `queue/queue.h`. ENTER and LEAVE stay off the advertised list. The snapshot id is 3. This repository does not define the body.

## Out of scope

- A ruleset body. This repository does not define `load`, `apply`, or `legal_actions`.
- The daemon that calls the export. That program is the server repository.
- Table schema and `event_kind`.
