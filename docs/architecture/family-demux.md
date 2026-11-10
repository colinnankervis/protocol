# Caste demux

A unit `actor_id` is 1:1 with an entity body. On a connection it selects that body's entity frame. It is required on snapshot, delta, command, result, reject, and capability-request when the frame is about a body.

A frame with no `actor_id` is the system frame of that connection. Every script connection has one. The session account is not a unit `actor_id`.

## Which connection

Script login is only `PROTO_LOGIN_AGENT` (2). `PROTO_LOGIN_AGENT_FAMILY` is deleted. A type 3 frame is refused. One agent key may hold many connections, one per loaded caste. A second socket is accepted. `caste.id` is the only routing id. `caste_type` names the script and does not select the socket. The worker slot is a reusable grid cell and is not that id. `agent.id` and `caste.id` can numerically collide. That collision does not select a socket.

The host places the slot and allocates `caste.id`. After HELLO the worker sends `PROTO_VIEW_CASTE` (type 15, 8 bytes). `caste.id` is not inside `LGN1`. Communication routes a caste capability by that registration. The CAP1 header actor must be on the connection's roster.

## Roster

The roster is the unit `actor_id`s of that caste. Login does not fill it and does not `ENTER`. `spawnunit` and unit death do. `spawnunit` is action 20 and takes `caste.id`. Zero bodies is valid. Every ready connection stays open to births. Login does not spawn a body.

## Widths

Type 15 is 8 bytes. Type 16 is 24 bytes: op, reserved 0, `actor_id`, `object_id`. Birth is op 1 and death is op 2. A caste capability is a 16-byte CAP1 header plus the s-expression. `PROTO_CAPABILITY_MAX` bounds the s-expression, not the header. The session annex stores the s-expression alone.
