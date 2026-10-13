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
| `map/` | sim edits the cache; the map controller commits it to the store under the chunk lock; rsync copies only the store | comm, the map controller, other shards, a host-local admin tool |
| `queue/` | the session's comm thread | sim |
| `schedule/` | sim | the log, as the kind of an event sim already ran |
| `view/` | comm sends the stream; the client or agent/run sends commands | text, gui, the small agent client, agent/run |
| `auth/` | historian | master and comm, and only as a token |
| `handoff/` | historian for a join; master for a shard crossing | master, then comm |
| `control/` | PHP, on the master listener | the master daemon |
| `login/` | the client or an agent thread, on the communication port | the communication daemon |
| `log/` | any process, as an insert | historian readers |
| `lock/` | the lock process | sim, comm, the map process |
| `mind/` | agent/train publishes; historian stores the bytes | agent/run installs one by id |

`lock/` and `mind/` are here because those records cross a process.
The lock pool is a process sim and comm both call. Minds, cultures,
and genomes move between train, the historian, and run.

A player client never maps the game. The admin tool is the exception,
and only on the simulation host. Graphic hints are an id. Drawing is
the client's job.
