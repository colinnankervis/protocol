# Scaffold

The shared map is one scaffold memfd on fd 16 and one queue slab on fd 9. Fd 5 is unused. The control region does not grow and does not store a file descriptor. `map_count` stays 1.

Simulation and communication both map the areas below. Message maps neither. The master creates the memfds and does not map them. Spawn of the descriptors is `master/docs/architecture/master-daemon.md`. What a leaf image means, and how a missing leaf is filled, is `ruleset/docs/architecture/map6.md`. How the workers publish and flush is `simulation/docs/architecture/simulation-daemon.md`. How a session stitches and remembers leaves is `communication/docs/architecture/map6.md`.

## Descriptors

The fixed descriptors stay. Fd 3 is the supervisor socket. Fd 4 is the control region. Fd 6 is communication's listen socket. Fd 7 is message to communication. Fd 8 is communication to message.

Fd 5 is not a map in this phase.

Fd 9 is the queue slab. It is one memfd. The leaf count is an array inside that file, not a descriptor per leaf. Fds 10 through 15 stay unused.

Fd 16 is the scaffold. It is one memfd, control-region map slot 0, so `map_count` is 1. The map range reserved for later slots is fds 16 through 23, eight slots, the existing `PROTO_CONTROL_REGION_MAP_CAP`. This phase uses fd 16 only. Slot `i` is fd `16+i` in both children. The number is that convention. It is not a field in the control region.

A master that has not learned the file length creates each memfd empty. Simulation `ftruncate`s both, publishes the scaffold length, and only then publishes ready. Communication maps after that word. Neither length changes after ready. A leaf past the formatted count is a new format and a new process start.

## Control slot

`map[0].nbytes` is the scaffold file length, one mapping, written before ready and not written again. It is not one leaf image.

`map[0].front_offset` is not a leaf cursor. Each leaf carries its own `sequence`, `present`, and `front` in the scaffold directory. Communication copies one leaf while that leaf's `sequence` is even and unchanged across the copy. It does not take the slot rwlock.

## On disk

`map_creator` writes this file. Simulation reads it at startup and copies the geometry and the previews into the memfd. Communication does not open it.

The store directory holds `scaffold` and `leaf/<index>.str`. `scaffold` is SCF6 (`proto_scaffold6_hdr` in `map/map.h`). It is not the memfd and it is not an STR6. The header is 24 bytes: magic, version, `side`, the seed, `leaves_wide`, `branch_tile`, and a reserved word. This phase writes `side` 200, `leaves_wide` 4, and `branch_tile` 2. One hundred terrain bytes follow for each leaf, in leaf-index order, coarse y=0 first. The leaf count is `leaves_wide` squared and is fixed at format time.

Neighbors are `(lx ± 1) mod leaves_wide` and `(ly ± 1) mod leaves_wide`. The file does not store a neighbor table. Branch id is `by * (leaves_wide / branch_tile) + bx` with `bx = lx / branch_tile` and `by = ly / branch_tile`. It is not stored. Images, sequence, present, front, and the owner stay out of this file.

## Scaffold memfd

Magic `SCM6` (`proto_scaffold_mem_hdr` in `map/map.h`), distinct from SCF6. The header is 40 bytes: magic, version, `side`, `leaves_wide`, `branch_tile`, `worker_count`, `seed`, `leaf_count`, `stride`, and `images_off`. This phase writes side 200, leaves_wide 4, branch_tile 2, worker_count 16, and leaf_count 16.

Sixteen `proto_scaffold_leaf` records follow, 128 bytes each. A record holds `sequence` (even means stable), `present` (0 or 1), `front` (0, 1, or 2), `owner` (worker id), `phase` (0 idle, 1 local-complete), and the 100 preview bytes copied from the disk file.

The file is sparse. `ftruncate` to the full length does not allocate pages. A leaf with `present` 0 is a hole. Images start at `images_off`, page-aligned. Copy `which` of leaf `index` is at `images_off + (index * 3 + which) * stride`. `stride` is `proto_map6_image_bytes(40000)` rounded up to 4096. Cells in an image are leaf-local. `front` selects the published copy.

Simulation is the only writer of an image. It writes the back copy. The leaf seqlock covers the `front` store. A reader that sees `present` 0 does not copy the image. Changing `owner` does not clear `present`.

Communication reads an owner id only to wake that worker. The wake bytes live in the queue slab.

## Coordinates

World coordinates stay Cartesian. Leaf `(lx, ly)` covers the square whose origin is `(lx * side, ly * side)` and whose side is `side`. A cell `(x, y)` belongs to leaf `ly * leaves_wide + lx` after dividing by `side`. The 9×9 wire snapshot is unchanged: one origin, which may be negative, and 81 cells. A cell with no present leaf is terrain 0 and watermark 0, the same as a cell outside the built map.

## Queue slab

Fd 9 is `proto_queue_slab`, magic `QSL6`, version 2. The header stores `leaf_count` and `worker_count`. Then sixteen `proto_worker_wake` records (a process-shared mutex and cond). Then sixteen `proto_leaf_queue` records, each a process-shared mutex plus one `proto_action_queue`. Leaf `i` is record `i`. Many session threads enqueue. The worker that owns the leaf is the only reader. Session annexes (enter, capability, scan) stay on the session in the control region. Results stay in the leaf image.

A completed crossing records PROTO_RESULT_OK on the leaf the body left. Communication does not resubmit that step. A command with no OK that reaches a leaf the actor has already left completes as a session-local status. Communication resubmits on the leaf the published cell names. That status is not a view result. The client and the agent do not see it.

Worker condition variables sit in this slab, one per worker in the fixed pool. Communication signals the worker named by the mask. The signal and the worker's sleep take that worker's mutex.

## Out of this phase

Columnar branch records, weather, and voxel leaves are not in the scaffold. A later ruleset is another image header, not a mode of MAP6. File descriptors are not written into the control region. The queue slab is not a map slot and is not placed inside the image file.
