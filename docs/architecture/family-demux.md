# Family demux

A unit `actor_id` is 1:1 with an entity body. On a connection it selects that body's entity frame. It is required on snapshot, delta, command, result, reject, and capability-request when the frame is about a body.

A frame with no `actor_id` is the system frame of that connection. Every agent and family connection has one. The session account is not a unit `actor_id`.

## Which connection

Type `PROTO_LOGIN_AGENT` (2) is one live connection for that agent key. Type `PROTO_LOGIN_AGENT_FAMILY` (3) is one live connection per loaded caste of that family key. `caste.id` selects the connection. `caste_type` names the script and does not select it.

The host places the slot and allocates `caste.id`. Communication routes an inbound unit command to the connection whose roster contains that `actor_id`.

## Roster

The roster is the unit `actor_id`s of that caste. Login does not fill it and does not `ENTER`. `spawnunit` and unit death do. Zero is valid. Every ready connection stays open to births.

## Where the bytes are still open

Widths and versioning of the system frame, the entity frames, and the post-login registration of `caste.id` are TBD in `phase2a-family-protocol.md`. This note does not invent them.
