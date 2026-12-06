Control region
==============

The memory one simulation process and one communication process
share. The master allocates it and does not map it. The PHP listener
record is `docs/architecture/control.md` and `control/control.h`.
This file is the other region.


Allocation
----------

After the game config is resolved and before the core_daemons are spawned,
the master creates anonymous `O_CLOEXEC` memfds. One is the control
region. One is the queue slab. One is the scaffold. The master reads
`root_store_location` and joins `<game>/sim/` and that value. That
path is the store directory passed to simulation as `--map`. It is
not a memfd.

The control memfd is fd 4. The master creates it at
`sizeof(struct proto_control_region)` bytes. The queue slab is fd 9.
The scaffold is fd 16. Fd 5 is unused. The master creates the slab
and the scaffold empty and does not map them. The master holds the
descriptors until the core_daemons have been reaped, then closes
them. The last close drops the pages. A name in the filesystem is
not used. The master does not take the locks.

Simulation `ftruncate`s the slab and the scaffold, publishes
`map[0].nbytes` as the scaffold length, and only then publishes
ready. The communication daemon maps the published size after it
sees ready. `map_count` stays 1. `map[0].front_offset` stays 0.

Simulation and communication do not connect to each other. A map
that appears after ready is a later version of this region.


Mapping
-------

The simulation maps the control region, the queue slab, and the
scaffold read-write. It is the only initializer. It initializes the
process-shared locks, loads the store directory, publishes the
scaffold length, and store-releases the ready word. Task threads
start after that store. It does not tell the communication daemon
by socket.

The communication daemon maps the scaffold read-only, the queue
slab read-write, and the control memfd read-write. It acquire-loads
the ready word and starts no connection thread before that word is
visible. It does not initialize the locks.

If any of the core_daemons exits, including when simulation exits
before ready, the master stops the others, reaps all three, closes
the descriptors, and discards the region. A later attempt gets new
descriptors.


Contents
--------

The layout is `region/region.h`. The record is
`proto_control_region`. Its magic is `REG1`. A `CTL1` frame is not
this memory. The header's static asserts pin the offsets below.
Those numbers are the glibc sizes of the pthread objects on this
host. A libc that sizes those objects differently fails the build.

The region is 2847480 bytes.

- `ready` is at offset 8. It is a `uint32_t`. `0` is not ready.
  `PROTO_CONTROL_REGION_READY` (1) is ready. Publish is a
  store-release. Observe is an acquire-load. The simulation is the
  only writer of this word.
- `map_count` is at offset 12. This phase writes 1. It is written
  before publish and is not written again.
- `map` starts at offset 24. Each `proto_control_map_slot` is 80
  bytes. `map[0].nbytes` is the scaffold memfd length. The leaf
  seqlock, `present`, `front`, and `owner` live in that memfd.
  Communication copies one leaf while its sequence is even and
  unchanged. `front_offset` (slot offset 72) stays 0. `nbytes` is
  written before ready and is not written again. The rwlock is at
  offset 16 in the slot. The simulation initializes all 8 rwlocks.
  Communication does not take the rwlock. A slot at `i >= map_count`
  has `nbytes` 0 and `front_offset` 0.
- `session` starts at offset 664. There are
  `PROTO_CONTROL_REGION_SESSION_CAP` (64) sessions. Each session is
  44480 bytes. `mu` is at offset 0 in the session, `data` at 40,
  `space` at 88, and `queue` at 136. `enter` is one `proto_enter`
  at session offset 26800, after the queue. Communication writes
  it under `mu` when it admits ENTER. Simulation reads it when it
  applies that ENTER. It is not a queue slot. Session 0's queue
  field is at region offset 800. The slot layout is `queue/queue.h`.
  Commands are posted on the leaf queue in the slab (fd 9), under
  that leaf's mutex. The owning worker drains that queue. The
  session record keeps the ENTER annex, the capability annexes,
  and the scan text.
- `work_mu` is at offset 2847384. It covers `work_pending`.
  `paused` is the last word, at offset 2847476. A worker stores 1
  there after it publishes a paused tick. Communication does not
  write it. The region stays 2847480 bytes.

The simulation calls `proto_control_region_init`, which leaves
`ready` at 0, then writes `map[0].nbytes` as the scaffold length,
then calls `proto_control_region_publish`. The communication daemon
does not call init. Nothing looks a lock up by name.

`map.h` is the map image, not this struct. `lock.h` is the later
store-push claim table, and it is not a member here. This version
has no unnamed semaphore. The fixed locks are the session mutexes,
the session condition variables, the work mutex and condition
variable, and the eight map rwlocks.


Occupancy monitoring
--------------------

Each leaf queue in the slab, each session queue field, and each
message-bus ring (`proto_msg_ring`) carries two additional words
for high-water monitoring:

- `max_occupancy` (uint32_t) — sticky high-water mark of
  `(write_index - read_index)` or `(post - pull)`. Updated only by
  the producer on a new high. One relaxed load + conditional store.
- `last_threshold` (uint32_t) — 0, 5, 10, 25, 50, 75, 90, 95, or 100. Written only
  by the process's existing logger thread after it computes the
  percentage from `max_occupancy`.

The producer path never computes percentages or thresholds. The
logger thread (already present in simulation, communication, and
message) periodically reads `max_occupancy`, derives the highest
threshold crossed, stores it in `last_threshold` if higher, and
emits one row to the `admin_log` table. Short spikes are captured
because `max_occupancy` is sticky.

On an action queue the words are at offsets 32 and 36. On a
message ring they are at offsets 32 and 36, inside the 64-byte
head. The simulation logger writes `last_threshold` on the leaf queues.
The communication logger writes it on the comm-to-message
ring. The message logger writes it on the message-to-comm ring.

The words are naturally aligned so a future read-only admin tool
can sample them via `/proc/<pid>/mem` or a mapped memfd without
tearing.


Map image
---------

A map memfd is `map/map.h`. The live image is a MAP6 header,
`cell_count` `proto_map6_cell` records, then the object slots and
the `proto_map6_*` trailer. That concatenated image is what
communication copies. Ruleset 6 keeps cells and entities in one
`STR6` file at the map path. The cells section is a `MAP6` image.
The entity section is an `OBJ6` image. The component records are
the OBJ6 prefix. What a cell means, how an action
changes the image, and which actions are legal is the ruleset
contract (`ruleset.md`). The image layout stays here and in `map.h`.
The published cache is magic `MAP6`. Its count word is
the number of objects that have a position. `PROTO_MAP6_OBJECT_CAP`
slots are reserved, and a trailer after those slots carries
`sim_tick`, the component summary (`proto_map6_pub`), that tick's
`proto_map6_result` records, the fixed `proto_map6_affords` block,
and the `proto_map6_cargos` block. `nbytes` is one
copy, including the trailer. `front_offset` selects it. Contained
items are not in the object array. The affordance block and the
cargo block are not written to the store file. The memfd
afford block is unfiltered. Omitting another actor's DEPOSIT, KICK, DESTROY, CREATE,
MODIFY_TERRAIN, TRACE_MODE, and TRACE_TARGET actions is a wire rule, not a region-size change. The region size
stays 2847480.

The cache reserves `PROTO_MAP6_OBJECT_CAP` object slots.
`object_count` is the live count. Unused slots stay zero.
`nbytes` is one image and does not grow when a player enters.
The store file is the `STR6` container, not that image. A player
object's id is `PROTO_PLAYER_OBJECT_BASE` plus the account id.
Map-file objects use ids below that base.

The simulation world thread is the only writer of cells and
objects. It applies a queued slot through the ruleset
(`ruleset.md`). The slot layout stays `queue.h`. The
communication daemon reads the cache. It copies the published
bytes when `map[i].sequence` is even and unchanged across the
copy. For ruleset6, `generation` on the chunk increases by one
after the whole tick, together with `sim_tick`.
The snapshot carries that generation, and a ruleset6 snapshot
also carries `sim_tick`. This file does not make those one field.

Fog of war is not a field. The communication daemon omits hidden
units when it builds a view. A player client does not map this
image. An admin tool on the simulation host may.


Publish
-------

The memfd holds three copies of one image. `nbytes` is one copy.
`front_offset` selects the published copy. Zero is the base. The
world thread is the only writer, and it writes Back. The seqlock
section stores `front_offset` and does not copy the map.
`sequence` is odd across that store and even when the copy is
stable. `read_index` advances only after that store. Communication
copies while `sequence` is even and unchanged. It does not take
the map rwlock. The rotate is
`simulation/docs/architecture/simulation-daemon.md`.


Persistence
-----------

`flush` is the file switch. `0`, and a missing key, does not start
a flush thread and does not write. `1` does. The value `objects`
is rejected. The world thread copies the cells and the entities
into the selected ruleset's store buffer. Ruleset 6 writes one STR6
file. The flush thread writes that buffer to
`path.tmp`, fsyncs, and renames it over the map path. The
affordance block, the cargo block, and the result records are not
in the file. MySQL is not on the world thread or the flush thread.
The logging thread remains the only database holder, and it stays
off this path.

A crash loses a change that has not been flushed. The last complete
file is what the next start loads. The thread is the simulation
note above.


Store push
----------

The map manager is a thread inside the simulation. It pushes a
finished cache image to the store and clears `PROTO_MAP_DIRTY`.
The thread is not a separate process. The core_daemons reach
ready without it.

`lock/lock.h` is the claim table for that push. The pool is a fixed
set of the same process-shared locks, initialized once, and only as
large as the pushes in flight. The map thread checks a slot out,
holds `PROTO_LOCK_EXCLUSIVE` for one chunk, writes the store, clears
`DIRTY`, and returns the slot. Callers see `pool_index`. The
exclusive lock covers the push. It does not cover rsync. Rsync
replicates only the store. The live cache is never rsynced. There
is no second replication message. A chunk is the lock granule and
the cache granule.

The communication daemon does not claim `PROTO_LOCK_SHARED` to read.
The seqlock is the read. The lock manager is the API both
children include. There is no lock process and no map process.


Rejected
--------

- [rejected] A lock process or a map process. The master does not
  spawn either one.
- [rejected] System V semaphores, or named POSIX semaphores, as the
  core_daemons locks. The locks in `region.h` are pthread objects in the
  mapping.
- [rejected] A shared claim as the communication daemon's read of
  the cache.


Open
----

- The control region still holds at most 8 map slots. This phase
  uses one. The listener is fd 6. Fd 5 is unused. The queue slab
  is fd 9 and the scaffold is fd 16. See `docs/architecture/scaffold.md`.
- The map thread and the claim pool are specified. They are not
  required for core_daemons to become ready, and the claim pool is not
  in `region.h`.
- A map that appears after ready is not part of this version.
  `map_count` and the sizes stay as they were at publish.
- Commands are posted on the leaf queue in the slab. The session
  record keeps the ENTER annex, the capability annexes, and the
  scan text. The region size is unchanged.
