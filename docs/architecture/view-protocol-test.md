# View protocol test

Header-only suite. Includes `view/view.h`, `map/map.h`, `queue/queue.h`, and `common.h`. Builds byte images itself. No socket, no comm process, no sim, no client. `view.h` remains the layout. This file does not redefine those structs.

A case fails if a named field moves, a trailing record is ordered wrong, or an admission rule already in the header is dropped. Open items are not cases.

## Fixture

Little-endian. Natural alignment. One buffer per message.

- `proto_frame`, magic `PROTO_VIEW_MAGIC` (`VEW1`), then one payload
- `proto_view_hello`: `proto_token`, `game_id`
- `proto_view_actions`: one action id, then that `uint16_t`, then pad to 4 bytes
- `proto_view_snapshot`: `generation`, `flags`, `cell_count` 1, `object_count` 1, `ruleset_id`, `reserved` 0, `sim_tick`, then one `proto_map_cell`, then one `proto_map_object`. A ruleset5 fixture continues with `proto_view_names` and one `proto_view_name` plus its bytes and pad, then `proto_view_affords` and that actor's actions and targets, then `proto_view_cargo`. Count 0, 16 bytes, `cap` 8, the fixture account id, and no items is a legal minimum cargo section.
- a second snapshot, same `generation`, `PROTO_VIEW_MORE` set on the first
- `proto_view_command`: `proto_action.seq` 0, `action_id` from the ACTIONS image, `actor_id`, `x`, `y`, `target_id`
- one command whose `action_id` is not in that ACTIONS image
- one `proto_view_hint`: `hint_id` only
- one HEARTBEAT frame: type `PROTO_VIEW_HEARTBEAT`, `nbytes` 0, no payload bytes
- a `proto_action_queue` filled to `PROTO_QUEUE_CAP`

Counts stay inside `PROTO_VIEW_MAX_CELLS` (256), `PROTO_VIEW_MAX_OBJECTS` (128), and `PROTO_VIEW_MAX_ACTIONS` (64), except the bad-field cases.

## Cases

Layout

- `sizeof` and offset of `proto_frame`, `proto_view_hello`, `proto_view_snapshot`, `proto_view_actions`, `proto_view_hint`, `proto_view_command`, `proto_view_rejection`, `proto_view_result`, `proto_view_say`, `proto_view_names`, `proto_view_name`, `proto_view_cargo`, `proto_view_cargo_item`, `proto_map5_cargo_item`, `proto_map5_cargo_pack`, `proto_map5_cargos`, `proto_map_cell`, `proto_map_object`, `proto_action`
- multi-byte fields little-endian
- ACTIONS trailing ids pad to 4 bytes
- snapshot trailing order is cells, then objects. A ruleset 6 snapshot puts `proto_view6_window` and 81 `proto_map6_cell` records after the header, then the objects, then the name table, the affordance sets, and the cargo section. A ruleset 5 snapshot has the name table, then the affordance sets, then the cargo section after its cells and objects. Another ruleset id stops after the objects. Image length is `proto_map5_image_bytes(cell_count)`, not the literal 87688. The wire affordance trailer omits another actor's DEPOSIT action. TRACE_MODE and TRACE_TARGET are omitted the same way. `action_count` is the number of records written.
- `ruleset_id` follows `object_count`. 0 names no ruleset. 5 is ruleset5. `sim_tick` follows `reserved`. The cell record has a flags word. `proto_map_object` is 40 bytes. `agent_mark` 0 zeroes the vital bytes and `actor_id`. HELLO is 104 bytes, with `game_id` still at offset 56. The id is the ruleset contract (`ruleset.md`)
- `PROTO_VIEW_RESULT` carries `action_id`, `result_code`, and `detail`. It is distinct from `PROTO_VIEW_REJECT`.
- `PROTO_VIEW_SAY` carries `account_id`, `text_len`, `name_len`, 80 text bytes, and 20 name bytes. `sizeof` is 112. The client sends `account_id` 0. A bad text length, a bad name length, a text byte that is not printable ASCII, a name byte that is not a letter or a digit, or a non-zero tail is `PROTO_VIEW_REJECT_BAD_FIELD`.

Admission

- frame magic, version, type, and `nbytes` match the payload
- `cell_count` above `PROTO_VIEW_MAX_CELLS`, `object_count` above `PROTO_VIEW_MAX_OBJECTS`, or `count` above `PROTO_VIEW_MAX_ACTIONS` is `PROTO_VIEW_REJECT_BAD_FIELD`
- a command `action_id` not in the latest ACTIONS image is `PROTO_VIEW_REJECT_NOT_ALLOWED` and does not occupy a slot
- client `seq` is 0; the stand-in assigns `seq` when it writes the slot
- the written slot keeps `action_id`, `x`, `y`, `target_id`. The live communication daemon replaces `actor_id` with the authenticated account. This stand-in keeps the fixture's `actor_id`
- the 257th command increments `dropped` and the reason is `PROTO_VIEW_REJECT_QUEUE_FULL`
- `PROTO_VIEW_MORE` is the only flag; both snapshots of a continued view share `generation` and apply as one unit or not at all
- a hidden object is absent from the snapshot, not present with a flag
- `hint_id` changes no field the command is allowed to carry
- a HEARTBEAT frame has `nbytes` 0 and occupies no queue slot
- a HEARTBEAT frame whose `nbytes` is not 0 is `PROTO_VIEW_REJECT_BAD_FIELD`

Reject reasons the header already names, and only those: `BAD_TOKEN`, `NOT_ALLOWED`, `FLOOD`, `BAD_FIELD`, `QUEUE_FULL`.

## Absent

Do not encode these. They are not in `view.h`.

- [open] REMEMBERED, and any `as_of` field
- [open] queued, started, interrupted, or cancelled records past `PROTO_VIEW_RESULT`
- [open] an event message

Add a case only after the field lands in the header.

## Out of scope

- server, client, and agent processes
- sockets and transports
- how comm builds the view
- palette, brick size, compression
- whether a revision is a presentation epoch or a sim tick
