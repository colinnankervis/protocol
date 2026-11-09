# Caste demux

A unit `actor_id` is 1:1 with an entity body. On a connection it selects that body's entity frame. It is required on snapshot, delta, command, result, reject, and capability-request when the frame is about a body.

A frame with no `actor_id` is the system frame of that connection. Every script connection has one. The session account is not a unit `actor_id`.

## Which connection

Script login is only `PROTO_LOGIN_AGENT` (2). `PROTO_LOGIN_AGENT_FAMILY` is deleted. A type 3 frame is refused. One agent key may hold many connections, one per loaded caste. A second socket is accepted. `caste.id` is the only routing id. `caste_type` names the script and does not select the socket. The worker slot is a reusable grid cell and is not that id. `agent.id` and `caste.id` can numerically collide. That collision does not select a socket.

The host places the slot and allocates `caste.id`. This cut does not send `caste.id` after `LGN1`. Communication routes an inbound unit command to the connection whose roster contains that `actor_id`. Frame widths stay TBD.

## Roster

The roster is the unit `actor_id`s of that caste. Login does not fill it and does not `ENTER`. `spawnunit` and unit death do. `spawnunit` is not built. It takes `caste.id`. Zero is valid. Every ready connection stays open to births. Nothing in this cut spawns a body.

## Where the bytes are still open

Widths and versioning of the system frame and the entity frames are TBD in `phase2a-family-protocol.md`. This note does not invent them. This cut does not send `caste.id` after `LGN1`.
