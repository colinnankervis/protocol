Control region
==============

The memory one simulation process and one communication process
share. The master allocates it and does not map it. The PHP listener
record is `docs/architecture/control.md` and `control/control.h`.
This file is the other region.


Allocation
----------

After the game config is resolved and before either child is spawned,
the master creates anonymous `O_CLOEXEC` memfds. One is the control
region. One more exists for each map the config names, in that order.
The master reads the map list far enough to open those descriptors.
Each map is one `map_location=` line. The path is relative to the
directory of the config file. The master reads the line with its
`key=value` reader. The order of the lines is the order of the
descriptors.

The control memfd is fd 4. The master creates it at
`sizeof(struct proto_control_region)` bytes. Map memfds start at
fd 5. The master holds the descriptors until both children have
been reaped, then closes them. The last close drops the pages. A
name in the filesystem is not used. The master does not take the
locks.

A master that has not yet learned a map's size creates that memfd
empty. The simulation `ftruncate`s it, publishes the size in the
control region, and only then publishes ready. The communication
daemon maps the published size after it sees ready.

The maps named in the config are already descriptors at spawn.
The children do not connect to each other. A map that appears
after ready is a later version of this region.


Mapping
-------

The simulation maps the control region and the map memfds read-write.
It is the only initializer. It initializes the process-shared locks,
loads the maps, publishes each size, and store-releases the ready
word. Task threads start after that store. It does not tell the
communication daemon by socket.

The communication daemon maps each map memfd read-only and the
control memfd read-write. It acquire-loads the ready word and starts
no connection thread before that word is visible. It does not
initialize the locks.

If the simulation exits before ready, the master stops the
communication daemon, reaps both, closes the descriptors, and
discards the region. A later attempt gets new descriptors.


Contents
--------

The layout is `region/region.h`. The record is
`proto_control_region`. Its magic is `REG1`. A `CTL1` frame is not
this memory. The header's static asserts pin the offsets below.
Those numbers are the glibc sizes of the pthread objects on this
host. A libc that sizes those objects differently fails the build.

The region is 11008 bytes.

- `ready` is at offset 8. It is a `uint32_t`. `0` is not ready.
  `PROTO_CONTROL_REGION_READY` (1) is ready. Publish is a
  store-release. Observe is an acquire-load. The simulation is the
  only writer of this word.
- `map_count` is at offset 12. It is the number of map memfds
  passed at spawn, from 0 through `PROTO_CONTROL_REGION_MAP_CAP`
  (8). It is written before publish and is not written again.
- `map` starts at offset 24. Each `proto_control_map_slot` is 72
  bytes. `nbytes` is the published size of fd `5+i`. The rwlock is
  at offset 16 in the slot. The simulation initializes all 8
  rwlocks. A slot at `i >= map_count` has `nbytes` 0.
- `session` starts at offset 600. This version has
  `PROTO_CONTROL_REGION_SESSION_CAP` 1. `mu` is at offset 0 in the
  session, `data` at 40, `space` at 88, and `queue` at 136. The
  queue in the region is therefore at offset 736. The slot layout
  is `queue/queue.h`. The communication thread is the only writer.
  The simulation is the only reader. The rules are
  `view-context.md`. Both take `mu`. `data` wakes the reader.
  `space` wakes the writer.

The simulation calls `proto_control_region_init`, which leaves
`ready` at 0, then writes `nbytes` for each live map, then calls
`proto_control_region_publish`. The communication daemon does not
call init. Nothing looks a lock up by name.

`map.h` is the map image, not this struct. `lock.h` is the later
store-push claim table, and it is not a member here. This version
has no unnamed semaphore. The fixed locks are the session mutex,
the two condition variables, and the eight map rwlocks.


Map image
---------

A map memfd is `map/map.h`. A `proto_map_chunk` is followed by
`cell_count` `proto_map_cell` records and then `object_count`
`proto_map_object` records. The same layout is the cache image and
the store image.

The simulation is the only writer of cells and objects. The
communication daemon reads the cache. It copies a chunk when
`generation` is the same at the start of the copy and at the end.
That generation is `proto_map_chunk.generation`. The view snapshot
has its own generation field. This file does not make them one
field.

Fog of war is not a field. The communication daemon omits hidden
units when it builds a view. A player client does not map this
image. An admin tool on the simulation host may.


Store push
----------

The map manager is a thread inside the simulation. It pushes a
finished cache image to the store and clears `PROTO_MAP_DIRTY`.
`valid_through_unix_ns` is the time that store image is valid
through. The thread is not a separate process. The pair reaches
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
The generation check is the read. The lock manager is the API both
children include. There is no lock process and no map process.


Rejected
--------

- [rejected] A lock process or a map process. The master does not
  spawn either one.
- [rejected] System V semaphores, or named POSIX semaphores, as the
  pair's locks. The locks in `region.h` are pthread objects in the
  mapping.
- [rejected] A shared claim as the communication daemon's read of
  the cache.


Open
----

- This version holds at most 8 maps named at spawn. The server
  passes one of them: the listener is fd 6, so the map memfd is
  fd 5.
- The map thread and the claim pool are specified. They are not
  required for a pair to become ready, and the claim pool is not
  in `region.h`.
- A map that appears after ready is not part of this version.
  `map_count` and the sizes stay as they were at publish.
