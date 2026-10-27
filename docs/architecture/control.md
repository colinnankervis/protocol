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

`create`, `start`, `stop`, `restart`, `delete`. These are the catalog
opcode strings. On the wire they are `proto_control_opcode` in
`control/control.h`: create 1, start 2, stop 3, restart 4, delete 5.
Application admin only. The daemon re-checks the role in `core` and
the catalog state before it acts.

A message is a `proto_frame` with magic `PROTO_CONTROL_MAGIC`
(`CTL1`), version `PROTO_LAYOUT_VERSION`, and `nbytes` set to the
size of one `proto_control`. The payload follows the frame. A login
hint is a raw game key on the communication port. It does not open
with this magic, so it cannot parse as one of these opcodes. Start
cannot parse as delete. `delete` is the teardown request. The master
writes `destroy-requested` and only then drops the database. That is
the only drop.

Every payload carries the catalog id and the shared key. The key is
32 bytes on the wire, compared in full. The files store those bytes
as 64 hex characters. `openssl rand -hex 32` prints them. The master
reads `/etc/gamed/control.key` and refuses control messages while
that value is absent. PHP reads the same value from the `[control]`
section of its gameweb credential file and sends it on create,
start, stop, restart, and delete. That is how the admin pages
command the master, so both files hold the same digits: the master
reads one, and PHP reads the other. The operator writes both when
the cluster is stood up. The key is not a session token, not a
game login key, and not a password hash. Create also
carries the game name, database name, config name, and host id.
The other opcodes send those lengths as 0. The master reads those
names from the catalog row. PHP inserts the pending row and waits
on status. PHP does not advance the row.

This file is the constraint list. The record is `control/control.h`.


Not this region
---------------

The simulation and communication pair share a control memfd. That
region is `region/region.h`, described in
`docs/architecture/control-region.md`. It is not a `CTL1` frame
and it is not `control/control.h`.
