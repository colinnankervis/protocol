# protocol

Schemas only. A directory here is a layout that more than one process
shares. The server, client, agent, and historian repositories do their
own work and include these records. The same name in another repository
is the implementation, not a second definition.

Multi-byte fields are little-endian. Structs use natural alignment.
Nothing in this tree is a process, a PHP script, a shader, or an SBCL
image. The SQL `CREATE TABLE` statements live in `historian/schema`,
written to match these fields, for both SQLite and MySQL.

| Schema | Writers | Readers |
|---|---|---|
| `queue/` | the session's comm thread | sim |
| `rulesets/` | a ruleset library exports `sim_rulesetN_export` | the simulation calls `load`, `apply`, and `legal_actions` |
| `region/` | the simulation initializes the control memfd and publishes ready and the map sizes | the communication daemon reads the region and writes the session queue |
| `map/` | the simulation writes the cache image in the map memfd | the communication daemon reads it; a host-local admin tool may map it |
| `lock/` | the simulation initializes the store-push claim table and is the only process that claims a slot | the communication daemon includes the layout and does not claim a slot to read |
| `schedule/` | sim | the log, as the kind of an event sim already ran |
| `view/` | comm sends the stream; the client or agent/run sends commands | text, gui, the small agent client, agent/run |
| `auth/` | historian | master and comm, and only as a token |
| `handoff/` | historian for a join; master for a shard crossing | master, then comm |
| `control/` | PHP, on the master listener | the master daemon |
| `login/` | the client or an agent thread, on the communication port | the communication daemon |
| `log/` | any process, as an insert | historian readers |
| `mind/` | agent/train publishes; historian stores the bytes | agent/run installs one by id |

`mind/` is here because those records cross a process.
Minds, cultures, and genomes move between train, the historian, and run.

`region/` is the control memfd, `region/region.h`. The simulation
initializes it and publishes ready. The communication daemon reads
it and writes `session[i].queue` for the connection it owns. `map/` is the map memfd image.
What that image means, and which actions are legal, is the ruleset
contract in `rulesets/ruleset1.h`. `rulesets/ruleset3.h` declares the ruleset3 export. `rulesets/ruleset4.h` declares the ruleset4 export. `rulesets/ruleset5.h` declares the ruleset5 export. `docs/architecture/ruleset.md`
describes it. There is no ruleset body in this repository.
`lock/` is the later store-push claim table and is not a member of
`region.h`. There is no map process and no lock process. The control
memfd is not the `control/` listener record.
`docs/architecture/control-region.md` describes the region.

A player client never maps the game. The admin tool is the exception,
and only on the simulation host. Graphic hints are an id. Drawing is
the client's job.
