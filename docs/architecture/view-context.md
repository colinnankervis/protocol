# View context

## Goal

Comm publishes one observation-and-action stream. A text client, a GUI client, the small agent client, and agent/run receive the same facts and the same legal actions for an equivalent observer. Fidelity is a client mapping of those facts. Comm is the only public face. Sim never speaks to a client.

## Decisions

- The wire carries what the observer may know: cell occupancy, object identity, events, and affordances. Drawing is the client's job. A graphic hint is an id, optional and non-normative.
- Perception is applied by comm per observer before send. Fog is omission, not a flag on a hidden unit.
- Knowledge states are UNKNOWN, VISIBLE, and REMEMBERED(as_of). UNKNOWN is absence. Empty and unknown are different. Remembered state is authoritative on the server, so an agent and a human hold the same stale facts.
- A published revision is one coherent observation. Deltas apply against the last revision the client acknowledged, as one atomic set. A presentation revision is not a simulation tick.
- A cell and an object are different addresses. Dig-here does not follow a creature. Attack-this-object does not name a former cell.
- Pick is client-local against the last applied observation. The command names a semantic target: cell, region, object, or direction. Hover does not cross the wire.
- A command is an intent. Comm checks framing, token, that action_id is in the latest ACTIONS message, that the target is in the observer's knowledge under that action's rule, and rate. Comm then writes one slot on that session's action queue in the control memfd. Which actions are legal, and how an applied slot changes the map, is the ruleset (`ruleset.md`). Sim calls that contract. Queued is not happened. control-region.md.
- Comm reads a map chunk from the map memfd when `proto_map_chunk.generation` is stable across the copy. It does not take the chunk lock to build a snapshot. What the cells mean is the ruleset's policy. The image layout stays `map.h`. ruleset.md.
- Effects travel on later snapshots, object updates, and events. A result record correlates a request only. No private sim reason on the result.
- Request ids are deduplicated so a retry does not enqueue twice.
- Subscription may narrow the perceivable set. It cannot widen it.
- Default bind is one observer per session. actor_id stays on the action so a later multi-unit session does not change the slot.
- Stale-target policy is per action: requires_visible, allows_remembered, allows_unknown.
- Cell occupancy is the fact. A sub-voxel offset or facing is a fact only if an action reads it; otherwise it is a hint.
- Account kind (player vs agent) is telemetry. Comm does not branch observation or actions on it.

## Constraints

- Same name in another repository is the implementation, not a second definition.
- Comm is the only writer of the session action queue. Sim is the only reader. The queue lives in the control memfd.
- A player client never maps the game. The admin tool is the exception, and only on the simulation host.
- Hidden units are absent, not flagged.
- Kinds and affordances must match what the observer is allowed to notice. A concealed door is the appearance class of a wall, with no open, until detection says otherwise.
- Leaving sight is not destruction. Do not send destroyed when the observer only lost the object.
- An action result must not leak facts that are not also in the view.
- Rate limits and action costs apply to players and agents alike.

## Rejected

- [rejected] Framebuffer, glyph grid, or mesh on the wire. Those lock fidelity into comm and privilege one client.
- [rejected] Sim as a public face, or any side channel from sim to a client.
- [rejected] Sending air, or any filler, for unseen space.
- [rejected] Hover or selection state as a protocol message. A designation that persists is an action, not cursor state.
- [rejected] Observer-scoped object ids as the default. Stable ids stay unless identity across fog is itself a secret.
- [rejected] Client-owned memory as the fairness baseline. A perfect agent memory and a forgetful human memory are not the same information held.

## Open

- Reconciliation with the current planar cell (x, y) in map/ and view/. This context treats the published view as a voxelization of a sparse geometric map. The layouts are still planar.
- REMEMBERED is decided as server-authoritative memory. It is not a field on proto_map_cell.
- `PROTO_VIEW_RESULT` is the success or failure of an applied action. Queued, started, interrupted, and cancelled are still not message types. Admission failure stays `proto_view_rejection`.
- Events as a fairness layer are not a message type yet.
- Palette, brick size, and compression follow the semantics and are not chosen.
- Timing gate: a pausable resolution step is the working default. based_on_revision is advisory except for actions marked requires_visible.

## Interfaces and invariants

- The client's first message is the login frame in login/login.h, not HELLO. On success comm speaks first and sends HELLO. The fill of that record is login.md. HELLO is not a place the client names its account, its kind, or its game.
- Stream: proto_frame with PROTO_VIEW_MAGIC. Types: HELLO, SNAPSHOT, ACTIONS, HINT, COMMAND, REJECT, HEARTBEAT, RESULT, SAY.
- HEARTBEAT is type 7. `nbytes` is 0 and there is no payload. The client may send it after HELLO. Comm treats a well-formed frame as activity. It is not a command, it is not queued, and it is not an ACTIONS id. A malformed frame is refused like any other. The idle limit is the communication daemon's, not a field in the frame. A heartbeat gets no reply. A later SNAPSHOT is a map change, not a heartbeat response.
- SAY is type 9. The payload is `proto_view_say`: `account_id`, `text_len`, `name_len`, 80 text bytes, and 20 name bytes. `sizeof` is 112. The name is the username the client shows in the top bar. `name_len` is 1 through 20, and each byte is a letter or a digit. The client sends `account_id` 0. Comm writes the authenticated account and sends that record to every live connection. It is not an action.
- Snapshot carries generation, flags, ruleset_id, sim_tick, proto_map_cell records, and proto_map_object records. ruleset_id is the small id from the ruleset contract. 0 names no ruleset. 5 is ruleset5. sim_tick is the ruleset5 tick. A ruleset5 snapshot appends a name table after the objects: a count, then (object_id, name) pairs. After that table it appends affordance sets: a count, then each actor's action ids and targets. Another actor's DEPOSIT, KICK, DESTROY, CREATE, MODIFY_TERRAIN, PAUSE, UNPAUSE, TRACE_MODE, and TRACE_TARGET actions are omitted from that trailer. `PROTO_VIEW_PAUSED` in `flags` means the tick is paused. `PROTO_VIEW_PAUSE_GM` means the pause switch is gm. After the sets it appends that account's cargo section, including a count of 0. A cell has a flags word. An object is 40 bytes. `agent_mark` 0 means the vital bytes and `actor_id` are absent. HELLO is 104 bytes and carries the display name. It does not carry the ruleset id. PROTO_VIEW_MORE continues one observation and repeats the same ruleset_id and the same sim_tick. Counts stay within PROTO_VIEW_MAX_CELLS and PROTO_VIEW_MAX_OBJECTS. After the first observation, comm may send SNAPSHOT and ACTIONS again when the published generation changes. For ruleset5 it also forwards one RESULT frame for each applied action of that observer. The client reads a stream of frames. ruleset.md.
- ACTIONS advertises the action ids the next command may use. Those ids are the ruleset's legal_actions for this observer. A command action_id must be one of those ids. ruleset5 reads them from the published affordance set. A movement id is present only when a destination cell looked enterable. HARVEST (9) is present when the source entity is within Chebyshev distance 1 and the action would succeed. DEPOSIT (10) is present for this account when the set lists at least one carried item. KICK (11), DESTROY (12), CREATE (13), and MODIFY_TERRAIN (14) are present for a game master. PICKUP (15) is present when a ground item is in range and the pack has room. DROP (16) is present when the actor carries an item. A command that is not in the set fails with PROTO_RESULT_NOT_AFFORDED. ENTER and LEAVE are queue actions written by comm. They are not ACTIONS ids. ruleset.md.
- COMMAND is a proto_action. The client sends seq as 0. Comm assigns seq when it queues the slot, and it writes the authenticated account into actor_id. A client-supplied actor_id is not the queued value. Fields: actor_id, action_id, x, y, target_id.
- Queue: proto_action_queue, one per session, capacity PROTO_QUEUE_CAP. The region holds PROTO_CONTROL_REGION_SESSION_CAP sessions. control-region.md. A full queue increments that session's dropped count and comm refuses with PROTO_VIEW_REJECT_QUEUE_FULL. Other sessions are not affected.
- Invariant: for equivalent actors and observation contexts, every client receives the same perceivable cells, the same object ids the observer may know, the same events, and the same action set. Subscription size and hints may differ. Nothing else may.
- Invariant: a revision is applied entirely or not at all.
- Invariant: a target is legal only if it exists in the observer's view under that action's knowledge rule.

## Out of scope

- How comm builds the cached view from the geometric map.
- Client renderers and their projection of the view.
- Historian schema and debug logs.
- Wire encoding and transport.
- Interpolation and cosmetic-only pose.
