Control protocol
================

Messages from PHP to the master daemon. LAN only. Not a public port.

Transport
---------

TCP to the address in the master's topology file. The peer must be
the configured PHP host. Each message carries a key shared between
the PHP config and the daemon config. Source address is the network
gate, not the authorization.

Opcodes
-------

`create`, `start`, `stop`, `restart`, `delete`, `create-agent`,
`delete-agent`, `start-agent`, `stop-agent`, `restart-agent`,
and `reload-teams`.
These are the catalog opcode strings. On the wire they are
`proto_control_opcode` in `control/control.h`: create 1, start 2,
stop 3, restart 4, delete 5, create-agent 6, delete-agent 7,
start-agent 10, stop-agent 11, restart-agent 12, reload-teams 13.
`read-config` is 14. It is not a catalog opcode string.
`create-family` and `delete-family` are gone. Wire values 8 and 9
stay unused and are refused. The first five are application admin
only. Create-agent and delete-agent may also be sent by a game
master of that catalog id. `reload-teams` may also be sent by
that admin or that game master. It is a catalog opcode, not an
agent opcode. It asks the message process to re-read team tables
and does not stop the game or change catalog state.
Start-agent, stop-agent, and restart-agent send the name lengths
as 0. `reload-teams` sends them as 0 as well.
The daemon re-checks the role in `core` and the catalog state
before it acts. `actor_user_id` 0 is refused. A role that does not
match clears `opcode` and does not mark the game failed.

`read-config` sends the name lengths as 0. PHP does not write
`opcode`. It keeps the socket open and reads one reply frame. Reply
type 0 is followed by the file bytes, at most 65536. Type 1 is an
empty body when the file is missing, too large, or not this host's
game. Type 2 is an empty body when the actor is not an application
admin. The accept thread answers it. The request is not queued, no
child is signaled, and no catalog column changes. A bad peer, a bad
key, or any other existing refusal still closes with no reply. A
type outside this set, including 8 and 9, is still refused.

A message is a `proto_frame` with magic `PROTO_CONTROL_MAGIC`
(`CTL1`), version `PROTO_LAYOUT_VERSION`, and `nbytes` set to the
size of one `proto_control`. The payload follows the frame. A login
hint is a raw game key on the communication port. It does not open
with this magic, so it cannot parse as one of these opcodes. Start
cannot parse as delete. `delete` is the teardown request. The master
writes `destroy-requested` and only then drops the database. That is
the only drop.

Every payload carries the catalog id, the shared key, and
`actor_user_id`. That id is the `core.users` id of the person who
asked. It sits after the key. The payload is one `proto_control`.
The key is 32 bytes on the wire, compared in full. The files store
those bytes as 64 hex characters. `openssl rand -hex 32` prints
them. The master reads `/etc/gamed/control.key` and refuses control
messages while that value is absent. PHP reads the same value from
the `[control]` section of its gameweb credential file and sends
it on every opcode, with `actor_user_id` taken from the signed-in
user. That is how the admin pages command the master, so both
files hold the same digits: the master reads one, and PHP reads
the other. The operator writes both when the cluster is stood up.
The key is not a session token, not a game login key, and not a
password hash. Create also carries the game name, database name,
config name, and host id. Create-agent and delete-agent put the
agent name in `config_name` and send the other lengths as 0. The
agent name has the same shape as the other names: a leading
letter, then letters, digits, and underscore, at most 32 bytes.
Start, stop, restart, delete, and reload-teams send every name
length as 0. The master reads the game names from the catalog
row. PHP inserts or updates the pending opcode and waits on
status. PHP does not advance the row. Create-agent and
delete-agent do not change catalog state. PHP learns those two
by reading the agent row. `reload-teams` does not change catalog
state either. The master signals the message child and clears
the opcode.

This file is the constraint list. The record is `control/control.h`.


Not this region
---------------

Simulation and communication, two of the core_daemons, share a control memfd. Message does not. That
region is `region/region.h`, described in
`docs/architecture/control-region.md`. It is not a `CTL1` frame
and it is not `control/control.h`.
