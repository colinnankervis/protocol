# Phase 2a: Caste load and unit frames

Protocol and communication side. Companion to agent `phase2b-worker-demux.md` and simulation `agent-spawn.md`.

A caste is a species: one loaded genome, one army, one connection. A row in `caste` is not a soldier. `soldier-12` is the twelfth army of that script in that family. Unit birth and death are ECS events on that army's system frame. They are not rows in MySQL.

Frame widths are still TBD. Do not invent them in an implementation pass.

## Login

`PROTO_LOGIN_KEY` (1) is a player. It expires. One account has one live socket. Players stay on the existing `ENTER` path.

`PROTO_LOGIN_AGENT` (2) is an agent key from the filesystem. It does not expire. One connection in the game may hold that key. A second login of the same key is refused. Two agent keys aimed at one file are two agents.

`PROTO_LOGIN_AGENT_FAMILY` (3) is a family key from the filesystem. It does not expire. Many connections may hold that key at once, one per loaded caste. `family_membership` names the family. It does not select the connection.

`LGN1` stays 32 key bytes for every type. The caste's routing id is presented on the view connection after the key matches and before that socket may receive a unit event. A second registration of an id this family already holds closes the new socket. The agenthost allocated that id, so this is a backstop.

The running daemon accepts a second type-3 login of the same family. Type 2 still refuses a second login of that key.

## No body at login

A type 2 or type 3 login does not `ENTER`. The session account is not a unit `actor_id`. `spawn_location` on the agent or family row does not place a body. The connection has a system frame and a roster of zero until `spawnunit`. Player login still `ENTER`s.

## Open roster

Every loaded script has a system frame. The roster starts empty. Entity frames appear when a later birth delivers an `actor_id`. A ready connection stays open to births. A script that should not own a body is never the target of `spawnunit`. An over-mind is that kind of script. The name is not special. A second load of that script is another caste.

A later rule may refuse a second over-mind. This cut does not.

## Commands

The agenthost picks the slot. The command names the key and the script.

```
loadagent  <key> <script>
loadfamily <family> <script>
unloadagent <key>
unloadfamily <caste_type>-<ordinal>
slots <worker>
```

Examples:

```
loadagent  testagent1  harvest
loadagent  testagent2  explorer
loadfamily testfamily1 soldier
loadfamily testfamily1 overmind
```

`loadagent` is login type 2. `loadfamily` is login type 3. `<script>` is `scripts/<script>.lisp`. The host fills the lowest empty `(worker, slot)` in `worker_slot`. A full grid inserts nothing and opens no socket. The reply names the placement, the routing id, and the display name, for example `worker1 slot 0 soldier-12 id 40`.

`unloadagent` and `unloadfamily` address that handle. `slots` prints the grid, empty rows included. One load operation on the control channel carries the kind and the two names. The running client parses `loadagent`, `loadfamily`, `unloadagent`, `unloadfamily`, and `slots <worker>`.

`spawnunit` is not this channel. It is a game-master action into the simulation. See `agent-spawn.md`.

## Routing

`caste.id` is the routing id, unique in the game, never reused. The display ordinal counts armies of one `caste_type` in one family and is also never reused. `soldier-12` is that ordinal, not the primary key, and not a unit. `spawnunit` takes the routing id.

A unit `actor_id` is assigned by the simulation and is 1:1 with that entity. It is not the session account. `:agent-id` is the authenticated agent or family. `:actor-id` is the body, on entity frames only. A frame with no `actor_id` is the system frame.

## Done

- Type 2 is one live login of that key. Type 3 is many live logins of that family key.
- One TCP connection per loaded script. The host chooses the slot.
- Login does not create a body. Every ready connection stays open to births.
- The host owns `caste` and `worker_slot`. Unit rosters are not stored there.
- Widths of the system frame, the entity frames, and the post-login caste-id registration remain TBD.
