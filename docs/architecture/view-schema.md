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

`proto_view_flags`

- `PROTO_VIEW_MORE` `1u << 0` — another snapshot follows

`proto_view_reject`

- `PROTO_VIEW_REJECT_BAD_TOKEN` 1
- `PROTO_VIEW_REJECT_NOT_ALLOWED` 2
- `PROTO_VIEW_REJECT_FLOOD` 3
- `PROTO_VIEW_REJECT_BAD_FIELD` 4
- `PROTO_VIEW_REJECT_QUEUE_FULL` 5

## Records

Named in `view/view.h`. Layout is that header.

- `proto_view_hello`: `token` (`proto_token`), `game_id`. Comm sends this after the login frame is accepted. The client does not send it. The fill is login.md. The layout is not redefined here.
- `proto_view_snapshot`: `generation`, `shard_id`, `flags`, `cell_count`, `object_count`, `ruleset_id`, `reserved`. Followed by `cell_count` `proto_map_cell` records, then `object_count` `proto_map_object` records. Counts stay within the MAX_ constants. `ruleset_id` is the small id from the ruleset contract (`ruleset.md`). 0 names no ruleset. 1 is ruleset1. 3 is ruleset3. 4 is ruleset4. `reserved` is 0. A cell has a flags word (`map.h`, map version 2). An object's flags word is the old reserved word. `PROTO_VIEW_MORE` means the view continues in the next snapshot, which carries the same `ruleset_id`. HELLO does not carry this id.
- `proto_view_actions`: `count`, `reserved`. Followed by `count` `uint16_t` action ids, then pad to 4 bytes.
- `proto_view_hint`: `hint_id`, `reserved`
- `proto_view_command`: `action` (`proto_action`). The client sends `seq` as 0. Comm assigns `seq` when it queues the slot.
- `proto_view_rejection`: `reason` (`proto_view_reject`), `reserved`, `action_id`
- `PROTO_VIEW_HEARTBEAT` has no struct. The frame's `nbytes` is 0.

## Heartbeat

`PROTO_VIEW_HEARTBEAT` is type 7. `nbytes` is 0. There is no payload and no timestamp in the frame. The client may send it after the view HELLO. Comm treats a well-formed frame as activity. It does not queue the frame, answer it, or list it in ACTIONS. A malformed frame, including a non-zero `nbytes`, is refused like any other bad frame. How long comm waits before it drops an idle socket is the communication daemon's limit. It is not a field in this header.

`proto_action` is defined in `queue/queue.h`: `seq`, `actor_id`, `action_id`, `reserved0`, `reserved1`, `x`, `y`, `target_id`. Not redefined here. A command `action_id` must be one of the ids from the latest ACTIONS message. Which ids are legal for an observer is the ruleset's `legal_actions` (`ruleset.md`). RIGHT is 1 and LEFT is 2. Those are the ids ruleset1 advertises. W is 5, A is 6, S is 7, and D is 8. Those are the ids ruleset3 and ruleset4 advertise: up, left, down, and right. ENTER is 3 and LEAVE is 4. Those two are written by the communication daemon and are not ACTIONS ids. ruleset1 and ruleset3 remove the player object on LEAVE. ruleset4 marks it offline. The per-session queue that holds the action is `proto_control_region.session[i].queue` in the control memfd (`control-region.md`). The cap is `PROTO_CONTROL_REGION_SESSION_CAP`. Applying the slot is the ruleset's `apply`.

## Absent from the header

- [open] REMEMBERED. No knowledge state and no `as_of` field on the snapshot or on `proto_map_cell`. Fog is omission: a hidden unit is absent, not flagged.
- [open] Action-result lifecycle. The header has REJECT only. No queued, started, completed, failed, or interrupted record.
- [open] Events. No message type and no event record.
