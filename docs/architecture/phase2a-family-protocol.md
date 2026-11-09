# Phase 2a: Login axis and per-slot routing

Protocol / communication side. Companion to agent `phase2b-worker-demux.md` and the simulation/communication notes.

Login and control are different axes. The login type says how many connections may authenticate with one key. The control frames say what one of those connections carries. A login type does not decide whether the script has a body.

## Login

`PROTO_LOGIN_KEY` (1) is a player. It authenticates through gameweb and it expires. One account has one live socket. Players are outside this cut.

`PROTO_LOGIN_AGENT` (2) is an agent key read from the filesystem. It does not expire. One connection may authenticate with that key at a time, wherever the worker sits, so that script exists once in the game. A second login of the same agent key is refused. Two agent keys aimed at the same file are two unique agents. That is the wrong tool for running one script twice. Use type 2 only for a script that is unique in the game.

`PROTO_LOGIN_AGENT_FAMILY` (3) is a family key read from the filesystem. It does not expire. Many connections may authenticate with that key at the same time. Each connection is one loaded caste. Use type 3 to load the same script more than once, and for an over-mind: each family has one, so an over-mind is not a game-wide type 2 key. Connections that present the same family key are related. `family_membership` names that relation. It does not pick which connection receives a body.

The communication daemon today closes a second login of the same family (`disconnect_second_login`), the same way it closes a second agent login. Type 2 keeps that refusal. Type 3 replaces it. That replacement is not implemented.

## Control

Every slot, of either login type, has one system frame and zero or more entity frames.

The system frame is the script's own channel. Spawn, death, desires, and inspection travel on it. It exists while the roster is empty. Entity frames are the bodies that script currently controls. `actor_id` is 1:1 with a body and selects the entity frame on that connection. A frame with no `actor_id` is the system frame. It is not a signal that the connection is a one-body agent.

Three roster sizes are the same shape:

- An over-mind never has an ECS body. Its roster stays 0. It logs in with its family's type 3 key, one over-mind per family. The system frame carries desires pushed by a player, and the player inspecting the over-mind's thoughts.
- A leader, such as a king, has a roster of 0 or 1. The body may be absent, spawned, destroyed, or replaced by promoting another unit. The script stays loaded across that.
- Many units, such as a few princes or many soldiers, have a roster of 0 to N. The system frame carries spawn, death, and desires from a leader or the over-mind. Each live `actor_id` has an entity frame. Those units share the slot's one TCP connection. That bundling is why a soldier does not open its own connection. Hundreds of per-soldier connections is the case this avoids.

## Connections

There is one `agentworker` process. There is no separate family worker. The worker opens one TCP connection per slot. The compiled slot limit is 8, so one worker opens at most 8 connections. That count is acceptable. The limit that matters is units on one connection, not connections on one process. A family may span workers. Each of those connections logged in with the family key.

## Routing a birth

A birth carries `caste_id` and `caste_type`. `caste_id` is unique within the family and selects the connection. `caste_type` names the underlying script. Two soldier scripts in two slots are two armies: the same `caste_type`, different `caste_id`s. `caste_type` alone cannot pick the connection.

When a script starts under a family key it presents the `caste_id` from the GM load. That integer is the instantiation of the script. Communication routes later births and deaths for that `caste_id` to that connection. The roster of the connection is the set of `actor_id`s that share its `caste_id`. Login does not create those rows. Spawn and death do. An empty roster is valid. A `caste_id` with no live connection is an error back to the simulation, not a new connection.

`caste_id` is unique among live connections of one family. Communication refuses the second connection that presents a `caste_id` the family already holds. The first connection stays up. The same `caste_id` on a different family key is a different caste. A type 2 key has one connection. Its `caste_id` is that slot's lane and does not have to be unique against other agent keys.

## Family load

A family load uses the same five tokens as the phase-1 command:

```
load <worker> <slot> <caste_type> <caste_id>
```

Example: `load worker1 0 soldier 1`

`caste_type` is the script, and the genome. The file is `scripts/soldier.lisp`. `caste_id` 1 is this load of that script. The display name of the instantiated caste is `<caste_type>-<caste_id>`, here `soldier-1`. The third token is not the family key file. Which family key that slot presents is still open. The line does not carry it. Phase 1 still treats the third token as a selector that names both `scripts/<selector>.lisp` and `<selector>.key`, and it still forces type 2.

## Frame layouts

Widths and versioning are TBD. The frames that need a layout are the system frame and the entity frames: snapshot, delta, command, result, reject, capability-request, spawn, and death, including where `caste_id` and `caste_type` sit on a birth. Do not invent those bytes in an implementation pass. A missing `actor_id` stays legal, because it is the system frame.

## Done

- Type 2 is one live login of that agent key. Type 3 is many live logins of that family key.
- One TCP connection per slot. The units of that slot share it.
- Births route by `caste_id`. `caste_type` names the script.
- A second live connection with the same family key and the same `caste_id` is refused.
- A family load is `load <worker> <slot> <caste_type> <caste_id>`. The display name is `<caste_type>-<caste_id>`.
- Each connection has a system frame and 0..N entity frames.
- An over-mind is type 3, one per family, roster 0. A leader is 0..1. Many units are 0..N.
- A script that is unique in the whole game is type 2. Two agent keys on one file are two agents.
