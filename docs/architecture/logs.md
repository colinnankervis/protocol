Log schemas
===========

Four streams. They do not share a table.

Master log
----------

System events in `core`. Start, stop, spawn, failure. Written by the
master daemon.

Communication log
-----------------

Player and agent session events in the game database. Requests,
connections, disconnections. Written by the communication daemon.

Simulation log
--------------

Game events in the game database. Scheduled events, events outside
player control, and the results of player actions. Written by the
simulation's logging thread. A request and its result are different
rows.

Agent log
---------

Agent tasks in the game database. Written by the AI agent daemon's
logging thread.

Operator audit
--------------

Separate from all four. In `core`. PHP writes it for DML it
committed. The daemon writes it for DDL and signals. No password,
token, or hash.

This file names the streams. Column lists wait on schema.md in the
historian repository.
