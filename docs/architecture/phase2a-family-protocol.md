# Phase 2a: Caste load and unit frames

Protocol and communication side. Companion to agent `phase2b-worker-demux.md` and simulation `agent-spawn.md`.

An agent owns a key. A caste is one loaded script of that agent. How many castes is the designer's choice of how many times to run `load`. There is no `many` column and no one-caste enforcement. A row in `caste` is not a body. `harvest-2` is the second stored ordinal of that script for that agent. Unit birth and death are ECS events on that caste's system frame. They are not rows in MySQL.

Registration is `PROTO_VIEW_CASTE` (type 15, 8 bytes) after HELLO. Birth and death are `PROTO_VIEW_ROSTER` (type 16, 24 bytes). `caste.id` is not inside `LGN1`.

## Login

`PROTO_LOGIN_KEY` (1) is a player. It expires. One account has one live socket. Players stay on the existing `ENTER` path. Players stay a separate login.

`PROTO_LOGIN_AGENT` (2) is the only script login. It matches that game's `agent` table. It does not expire. One key may hold many connections, one per loaded caste. A second socket is accepted. Sockets of one key share the account `PROTO_AGENT_ACTOR_BASE` plus `agent.id`. `close_account` still shuts only the first matching `user_id`.

`PROTO_LOGIN_AGENT_FAMILY` is deleted. A type 3 frame is refused.

`LGN1` stays 32 key bytes. `caste.id` is the type 15 frame after HELLO.

## No body at login

A type 2 login does not `ENTER`. The session account is not a unit `actor_id`. `spawn_location` on the agent row does not place a body. The roster starts empty until a type 16 birth. Player login still `ENTER`s. Script login does not `ENTER`. `proto_comp_identity.family_id` stays 0. `caste_id` on that record is `caste.id`.

## Open roster

Every loaded script has a system frame. The roster starts empty. Entity frames appear when a later birth delivers an `actor_id`. A ready connection stays open to births. A script that should not own a body is never the target of `spawnunit`. An over-mind is that kind of script. The name is not special. A second load of that script is another caste.

A later rule may refuse a second over-mind. This cut does not.

## Commands

The agenthost picks the slot. The command names the key and the script.

```
slots <worker>
load <key> <script>
load <key> <script> <ordinal>
load <key> <script> new
unload <key> <caste_type>-<ordinal>
drop <key> <caste_type>-<ordinal>
```

`loadagent`, `loadfamily`, `unloadagent`, and `unloadfamily` are not commands.

Examples:

```
load testagent1 harvest
load testagent1 harvest new
load testagent2 explorer
```

`load ... new` is the next ordinal, for example `harvest-2`, when `harvest-1` is still placed or still unplaced. A second bare `load testagent1 harvest` reattaches `harvest-1` if that row is the only unplaced `harvest`. Two unplaced rows are status 4 `ambiguous`. `<script>` is `scripts/<script>.lisp`, which loads the sibling fasl. The host fills the lowest empty `(worker, slot)` in `worker_slot`. `workers` is 1..16 and `slots` is 1..8. Eight slots is per worker process. One host holds 128 castes. The 129th load is status 4 `grid-full`. A full grid inserts nothing and opens no socket. The reply names the placement, the routing id, and the display name, for example `worker1 slot 0 harvest-2 id 40`.

`unload` addresses that key and that display name and keeps the caste row. `drop` deletes it. A bare `load` reattaches the only unplaced row of that script, or inserts when none is unplaced. `load ... <ordinal>` reattaches that unplaced display. `load ... new` always inserts. The split is the last `-` whose suffix is a decimal integer >= 1 with no leading zero. `slots` prints the grid, empty rows included. `proto_gm_admin` stays 108 bytes. `kind` is 0.

`spawnunit <caste_id> <x> <y>` is not this channel. It is action 20 on the game-master view socket. It takes `caste.id`. See `agent-spawn.md`.

## Routing

`caste.id` is the only routing id. The worker slot is a reusable grid cell and is not that id. `agent.id` and `caste.id` can numerically collide. That collision does not select a socket. `spawnunit` takes `caste.id`.

The display ordinal is one more than the maximum ordinal still stored for that agent and `caste_type`. `harvest-2` is that ordinal, not the primary key, and not a unit.

A unit `actor_id` is assigned by the simulation and is 1:1 with that entity. It is not the session account. On a caste capability the body id is the CAP1 header. The harvest s-expression stores that same id in `:agent-id` and does not send `:actor-id`. Communication does not parse the s-expression. The HELLO account is `PROTO_AGENT_ACTOR_BASE` plus `agent.id`. A frame with no `actor_id` is the system frame.

## Done

- Script login is only type 2. A type 3 frame is refused.
- One TCP connection per loaded script. The host chooses the slot. A second socket of the same key is accepted.
- Login does not create a body. Every ready connection stays open to births.
- The host owns `caste` and `worker_slot`. Unit rosters are not stored there.
- Type 15 is 8 bytes and type 16 is 24 bytes. `caste.id` is not inside `LGN1`. Unload keeps the caste row. `drop` deletes it.
