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

Create, destroy, start, stop, restart. Application admin only. The
daemon re-checks the role in `core` and the catalog state before it
acts. Byte layout is left to implementation. The constraints are not.

A login hint cannot parse as one of these opcodes. Start cannot parse
as destroy. Destroy runs only from a row already marked
destroy-requested, and it is the only path that drops a database.

Create carries the pending game name, database name, config name, and
host id. The master on that host resolves the config and spawns. PHP
inserts the pending row and waits on status. PHP does not advance
the row.

This file is the constraint list. Enumeration belongs to the
implementation that ties this repository to the master daemon.
