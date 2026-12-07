# View schema

Source of truth is `view/view.h`. This file names the fields that header already has. It does not redefine those structs.

## Frame

A socket message is a `proto_frame` (`common.h`) with magic `PROTO_VIEW_MAGIC` (`VEW1`), then the payload for `proto_view_type`.

## Constants

- `PROTO_VIEW_MAX_CELLS` 256
- `PROTO_VIEW_MAX_OBJECTS` 128
- `PROTO_VIEW_MAX_ACTIONS` 64

## Types

`proto_view_type`

- `PROTO_VIEW_HELLO` 1
- `PROTO_VIEW_SNAPSHOT` 2
- `PROTO_VIEW_ACTIONS` 3
- `PROTO_VIEW_HINT` 4
- `PROTO_VIEW_COMMAND` 5
- `PROTO_VIEW_REJECT` 6
- `PROTO_VIEW_HEARTBEAT` 7
- `PROTO_VIEW_RESULT` 8
- `PROTO_VIEW_SAY` 9
- `PROTO_VIEW_DELTA` 10
- `PROTO_VIEW_REQUEST_FULL` 11
- `PROTO_VIEW_CAPABILITY` 12
- `PROTO_VIEW_GM` 13
- `PROTO_VIEW_GM_REPLY` 14
- `PROTO_VIEW_CASTE` 15
- `PROTO_VIEW_ROSTER` 16
- `PROTO_VIEW_TEXT` 17

`PROTO_VIEW_DESIRE` is 25, `PROTO_VIEW_INSPECT` is 26, and `PROTO_VIEW_INSPECT_REQUEST` is 27. Desire and inspect use `docs/architecture/desire-inspect.md`. The request uses `docs/architecture/inspect-request.md`.

`PROTO_VIEW_LEAF_GRID` is 28. The payload is `proto_view_leaf_grid`, 32 bytes, and it has no actor id. `leaves_wide` and `side` are `uint16_t`, then `leaf_count` and `reserved` (0). `world_gen` is at offset 8. `live[16]` is at offset 16. The index is `ly * leaves_wide + lx`. `live[i]` is 0 or 1. 1 means that belief leaf exists in memory, including a leaf whose cells are all terrain 0. The array is the whole grid. A flag-clear login does not send it.

`proto_view_map_request` is 24 bytes: `world_gen`, `watermark`, `have_base`, `reserved`. `nbytes` 0 is the same as `reserved` 0: every live belief leaf. `reserved` `0xffffffff` (`PROTO_VIEW_LEAF_BODY`) names the leaf under this session's body. `reserved` in 1..`leaf_count` names leaf `reserved - 1`, so leaf 0 is 1 and leaf 6 is 7. Any other `reserved` is rejected. `have_base` is 0 or 1.

`proto_view_hello` is 104 bytes. `token` is 56. `game_id` is at offset 56. `name_len` is at 64, `name` is 32 bytes at 68, and `name_tail` is at 100. `name_len` is 0..32. Bytes past it are zero. The fill is `login.md`.

`proto_map_object` is 40 bytes. `flags` stays at offset 20. Bit 0 of that word is `PROTO_OBJECT_TAKES_ONE`, set on a hall that will take one more quantity-1 item. `agent_mark` is at 24. `health`, `thirst`, and `hunger` follow it. `actor_id` is at 32. `agent_mark` 0 means those four fields are absent and are zero. `agent_mark` 1 means the body has `PROTO_COMP_VITALS` and `PROTO_COMP_IDENTITY`. Deer, halls, and items use mark 0. `PROTO_RESULT_RELEASED` is 8.

`proto_view_flags`

- `PROTO_VIEW_MORE` `1u << 0` — another snapshot follows
- `PROTO_VIEW_PAUSED` `1u << 1` — the ruleset6 tick is paused
- `PROTO_VIEW_PAUSE_GM` `1u << 2` — the pause switch is the game master

`proto_view_reject`

- `PROTO_VIEW_REJECT_BAD_TOKEN` 1
- `PROTO_VIEW_REJECT_NOT_ALLOWED` 2
- `PROTO_VIEW_REJECT_FLOOD` 3
- `PROTO_VIEW_REJECT_BAD_FIELD` 4
- `PROTO_VIEW_REJECT_QUEUE_FULL` 5
- `PROTO_VIEW_REJECT_STALE` 6
- `PROTO_VIEW_REJECT_EXPIRED` 7
- `PROTO_VIEW_REJECT_BAD_SCHEMA` 8
- `PROTO_VIEW_REJECT_UNKNOWN` 9

`proto_result_code` is the gameplay outcome on `PROTO_VIEW_RESULT`. `REJECT` stays an admission failure before the slot is applied.

- `PROTO_RESULT_OK` 0
- `PROTO_RESULT_REJECTED` 1, a move into water, mountain, or off the grid. Deposit returns `REJECTED` with detail 0 only when the restore insert fails and the id is not back in the player list. Off-grid movement keeps `REJECTED` detail 0. `action_id` distinguishes them. Water and mountain still carry the terrain id in `detail`.
- `PROTO_RESULT_NO_TARGET` 2
- `PROTO_RESULT_EMPTY` 3, nothing to take. Harvest of a deer at quantity 0. Deposit of an id that is not in the pack is `NOT_AFFORDED`, not `EMPTY`.
- `PROTO_RESULT_FULL` 4
- `PROTO_RESULT_NO_ACTOR` 5
- `PROTO_RESULT_OUT_OF_RANGE` 6
- `PROTO_RESULT_NOT_AFFORDED` 7, the action and target are not in the published affordance set, a listed cell became occupied, or a deposit whose hall count is not exactly one

## Records

Named in `view/view.h`. Layout is that header.

- `proto_view_hello`: `token` (`proto_token`), `game_id`. Comm sends this after the login frame is accepted. The client does not send it. The fill is login.md. The layout is not redefined here.
- `proto_view_snapshot`: `generation`, `flags`, `cell_count`, `object_count`, `ruleset_id`, `reserved`, `sim_tick`. `ruleset_id` is at offset 20. `sim_tick` is at offset 32. The header is 40 bytes. The frame `nbytes` is this header. `cell_count` `proto_map_cell` records follow, then `object_count` `proto_map_object` records. Counts stay within the MAX_ constants. The window is `docs/architecture/map6.md`. When `ruleset_id` is 6, `proto_view6_window` and 81 `proto_map6_cell` records follow the header, then the objects, and a name table follows the objects: `proto_view_names` (`count`, `reserved`), then `count` names. Each name is `proto_view_name` (`object_id`, `len`, `reserved`), then `len` bytes, then zero pad to a 4-byte boundary. `len` is at most `PROTO_VIEW_NAME_MAX`. Affordance sets follow that table: `proto_view_affords` (`actor_count`, `reserved`), then `actor_count` actors. Each actor is `proto_view_afford_actor` (`actor_id`, `action_count`, reserved words), then `action_count` actions. Each action is `proto_view_afford_action` (`action_id`, `target_count`, `reserved`), then `target_count` `proto_afford_target` records (`entity_id`, `x`, `y`). `entity_id` 0 is a cell. A harvest target's `entity_id` is the source. A deposit target's `entity_id` is the carried item, and `x, y` are the hall cell. `action_count` is the number of action records that follow. DEPOSIT appears on the wire only for the connection's account. Another actor's entire DEPOSIT action is omitted. The cargo section follows the last affordance target: `proto_view_cargo` (`account_id`, `count`, `cap`), then `count` items. Each item is `proto_view_cargo_item` (`object_id`, `designation_id`, `quantity`, `name_len`, `reserved0`, `reserved1`), then `name_len` bytes, then the same 4-byte pad as `proto_view_name`. `reserved0` and `reserved1` are 0. `cap` is 8. Count 0 is the 16-byte header and no items. A ruleset id other than 6 does not append that table, those sets, or the cargo section. `ruleset_id` is the small id from the ruleset contract (`ruleset.md`). 0 names no ruleset. 6 is ruleset6. `reserved` is 0. `sim_tick` is the tick that published the view. A cell has a flags word (`map.h`, map version 2). An object's flags word is the old reserved word. `PROTO_VIEW_MORE` means the view continues in the next snapshot, which carries the same `ruleset_id` and the same `sim_tick`. HELLO does not carry this id.
- `proto_view_actions`: `count`, `reserved`. Followed by `count` `uint16_t` action ids, then pad to 4 bytes.
- `proto_view_hint`: `hint_id`, `reserved`
- `proto_view_command`: `action` (`proto_action`). The client sends `seq` as 0. Comm assigns `seq` when it queues the slot.
- `proto_view_rejection`: `reason` (`proto_view_reject`), `reserved`, `action_id`
- `proto_view_cargo`: `account_id`, `count`, `cap`. Ruleset 6, after the affordance sets. `sizeof` is 16.
- `proto_view_cargo_item`: `object_id`, `designation_id`, `quantity`, `name_len`, `reserved0`, `reserved1`. `sizeof` is 24. `name_len` bytes and the name pad follow. They are not inside the struct.
- `proto_view_result`: `seq`, `actor_id`, `target_id`, `action_id`, `result_code` (`proto_result_code`), `detail`. `detail` is the terrain id when a move is rejected for water or mountain, and 0 otherwise, including deposit. Deposit `REJECTED` detail 0 is only the failed restore whose id is not back in the player list. The frame type is `PROTO_VIEW_RESULT`. The ruleset emits one for every applied action, including success. It is not an admission `REJECT`.
- `PROTO_VIEW_HEARTBEAT` has no struct. The frame's `nbytes` is 0.
- `proto_view_say`: `account_id`, `text_len`, `name_len`, `text[PROTO_SAY_MAX]`, `name[PROTO_SAY_NAME_MAX]`. `sizeof` is 112. `PROTO_SAY_MAX` is 80. `PROTO_SAY_NAME_MAX` is 20. Communication does not accept this frame. A spoken line is `PROTO_VIEW_CHAT`. `docs/architecture/chat.md`. It is not an action and it is not a `PROTO_VIEW_RESULT`.

## Heartbeat

`PROTO_VIEW_HEARTBEAT` is type 7. `nbytes` is 0. There is no payload and no timestamp in the frame. The client may send it after the view HELLO. Comm treats a well-formed frame as activity. It does not queue the frame, answer it, or list it in ACTIONS. A malformed frame, including a non-zero `nbytes`, is refused like any other bad frame. How long comm waits before it drops an idle socket is the communication daemon's limit. It is not a field in this header.

`proto_action` is defined in `queue/queue.h`: `seq`, `actor_id`, `action_id`, `reserved0`, `reserved1`, `x`, `y`, `target_id`. Not redefined here. A command `action_id` must be one of the ids from the latest ACTIONS message. Which ids are legal for an observer is the ruleset's `legal_actions` (`ruleset.md`). W is 5, A is 6, S is 7, and D is 8: up, left, down, and right. ruleset6 advertises one of those ids only when the published affordance set has a destination cell for it. HARVEST is 9 and DEPOSIT is 10. Harvest is advertised when the published set has that entity within Chebyshev distance 1 and the action would succeed. A harvest command's `target_id` is that corpse. Deposit's command argument `target_id` is the carried item. Withdraw is opcode 24. Its command argument is an item id in a hall, a bag, or a living or dead player or unit pack. That field is `proto_action.target_id`. The simulation journal's `target_id` is the body the resource enters, defined in `historian/docs/architecture/schema.md`. `x` and `y` on that command are 0. Deposit names the single positioned hall or bag in range. KICK is 11, DESTROY is 12, CREATE is 13, MODIFY_TERRAIN is 14, PICKUP is 15, and DROP is 16. PAUSE is 1 and UNPAUSE is 2. `x`, `y`, and `target_id` on those commands are 0. A paused snapshot sets `PROTO_VIEW_PAUSED` in `flags`. `PROTO_VIEW_PAUSE_GM` means the pause switch is gm. KICK and DESTROY put the cell in `x` and `y`. A player result puts that account in `target_id`. CREATE's `target_id` is the designation, and 0 is refused. MODIFY_TERRAIN's `target_id` is terrain 1 through 5. PICKUP's `target_id` is the ground item. DROP's `target_id` is the carried item, and the cell must be empty. A ruleset6 move that is not in the published set returns `PROTO_RESULT_NOT_AFFORDED`. A listed cell that is missing or has terrain 1 or 5 returns `PROTO_RESULT_REJECTED`. ENTER is 3 and LEAVE is 4. Those two are written by the communication daemon and are not ACTIONS ids. TRACE_MODE is 17 and TRACE_TARGET is 18. A game master is offered them while `simulation_trace` is on. Mode `target_id` is 0 off, 1 unfiltered, or 2 on for one entity. Target `target_id` is a nonzero actor or entity id. `x` and `y` are 0. Neither command edits the map. CAPABILITY is 19, a marker. The s-expression lives in the session annex, and it is not an ACTIONS id. SPAWNUNIT is 20. `target_id` is `caste.id`, the cell is `x` and `y`, and `reserved1` is the owner agent account. SCAN is 21. The cell is `x` and `y`, `target_id` is 0, and the readout is `PROTO_VIEW_TEXT`.

`PROTO_VIEW_CASTE` is 8 bytes: `caste_id` and reserved 0. The worker sends it after HELLO. `PROTO_VIEW_ROSTER` is 24 bytes: `op`, reserved 0, `actor_id`, `object_id`. Op 1 is birth and op 2 is death. `PROTO_VIEW_CAPABILITY` on a caste socket is a 16-byte CAP1 header plus the s-expression. On a player socket the payload is the s-expression alone. `nbytes` counts the bytes on the wire. `PROTO_CAPABILITY_MAX` bounds the s-expression. `PROTO_VIEW_GM` is `proto_gm_admin` (108 bytes) and `PROTO_VIEW_GM_REPLY` is `proto_gm_reply` (520 bytes). `PROTO_VIEW_TEXT` is the game-master scan readout. `PROTO_VIEW_DELTA` is the delta path in `deltas.md`. `PROTO_VIEW_REQUEST_FULL` has `nbytes` 0. LEAVE keeps the player, the cell, the inventory, and the account. Flush only decides whether the leaf is written to disk. The value `objects` is not accepted. Ruleset 6 is `ruleset/docs/architecture/ruleset6.md`. The per-session queue that holds the action is `proto_control_region.session[i].queue` in the control memfd (`control-region.md`). The cap is `PROTO_CONTROL_REGION_SESSION_CAP`. Applying the slot is the ruleset's `apply`.

## Absent from the header

- [open] REMEMBERED. No knowledge state and no `as_of` field on the snapshot or on `proto_map_cell`. Fog is omission: a hidden unit is absent, not flagged.
- [open] Action-result lifecycle past `PROTO_VIEW_RESULT`. The header has an explicit success or failure code for an applied action. It still has no queued, started, interrupted, or cancelled record. Admission failure stays `PROTO_VIEW_REJECT`.
- [open] Events. No message type and no event record.
