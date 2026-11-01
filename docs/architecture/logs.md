Log schemas
===========

Four streams. They do not share a table. The operator audit is the
master log. There is no second master-log table.

Operator audit
--------------

System events in `core`. Start, stop, spawn, failure, DDL, and
signals. The master daemon writes those. A game config that omits
`ruleset_name` or `root_store_location` is one stop: one row, action
`config`, outcome `no_ruleset`, `no_map`, or `no_ruleset_map`, and
`actor_user_id` null. PHP writes a row for DML it committed. No
password, token, or hash.

Communication log
-----------------

Player and agent session events in the game database. Requests,
connections, denials, and disconnects. A disconnect names client,
idle, expiry, error, or a second login. Written by the communication
daemon. A heartbeat is not a row in this log. `user_id` is the
player. `agent_id` is the `agent` table id when the event is an
agent's. A player row leaves `agent_id` null. An agent row leaves
`user_id` null. A denial before a match leaves both null. The
shifted account id used on the wire is not stored in this column.

Simulation log
--------------

The high-level operator log is `simulation_log` in the game
database. It is always written. A row carries `sim_tick`,
`world_version`, `event_kind`, an optional `actor_user_id`,
`action`, an optional `target`, and `outcome`. Kinds cover world
start and stop, session start and stop, season, battle, and first
contact, coarse entity create, destroy, and release, and the
trace-control rows. The simulation logging thread is the writer.

`simulation_trace` is the debug extract. It is written while the
game config key `simulation_trace` is on and the row passes the
game-master filter. A row carries `sim_tick`, `world_version`,
`event_kind`, optional actor, target, action, and entity ids,
optional old and new values, `detail`, `log_rank`, and
`created_at`. Order by `sim_tick`, then `id`. `created_at` is
wall-clock. The view protocol is how an agent observes the world.
These tables are records only.

Agent log
---------

Agent tasks in the game database. Written by the AI agent daemon's
logging thread.

This file names the streams. Column lists are in schema.md in the
historian repository.
