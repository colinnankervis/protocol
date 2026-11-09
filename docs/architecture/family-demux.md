# Family demux

`actor_id` is 1:1 with an entity body. On a connection it selects that body's entity frame. It is required on snapshot, delta, command, result, reject, and capability-request when the frame is about a body.

A frame with no `actor_id` is the system frame of that connection. Every agent and family connection has one, whether or not it has bodies.

## Which connection

The connection is not chosen by `family_membership` and not by `actor_id`.

Type `PROTO_LOGIN_AGENT` (2) is one live connection for that agent key. Type `PROTO_LOGIN_AGENT_FAMILY` (3) is many live connections for that family key, one per loaded script. `caste_id`, unique in the family, selects among those connections. `caste_type` names the script and does not select the connection.

Communication routes an inbound command to the connection whose roster contains that `actor_id`.

## Roster

The roster is the `actor_id`s that share a `caste_id`. It is runtime state on that connection. Login does not fill it. Spawn and death do. Zero is valid.

## Where the bytes are still open

Widths and versioning of the system frame and the entity frames are TBD in `phase2a-family-protocol.md`. This note does not invent them.
