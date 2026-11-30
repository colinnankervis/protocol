# Scaffold

Unbuilt. The built map is one memfd on fd 5. That layout stays `control-region.md` and `map6.md`. This note is the next shared map. It does not grow `struct proto_control_region` and it does not store a file descriptor in that region.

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

## Scaffold file

The file is sparse. `ftruncate` to the full length does not allocate pages. A leaf with `present` 0 is a hole.

The header names the geometry:

- a magic and a version
- the seed
- `side`, which is 200 in this phase (`PROTO_MAP6_SIDE_MAX`)
- `leaves_wide` and `leaves_high`. The leaf count is the product. It is fixed at format time.
- the branch id of each leaf. A branch is a formatted set of leaves. It has no image and no queue in this phase.
- the neighbor table. Degree is 4. An edge that leaves the grid stores a negative index. North, east, south, and west are the order.

The directory is one record per leaf, in leaf-index order. The record holds `sequence`, `present` (0 or 1), and `front` (0, 1, or 2).

The images follow the directory. A leaf holds three page-aligned copies of one Ruleset 6 published image, the same MAP6 cache the built memfd holds for the whole world: the chunk, the cells, the object slots, and the `proto_map6_*` trailer. Affordances, cargo, and results stay in that cache and stay out of the STR6 file. The address of copy `which` of leaf `index` is

`images_base + (index * 3 + which) * stride`

`stride` is the page-aligned length of one copy. `front` selects the published copy.

Simulation is the only writer of an image. It writes the back copy. The leaf seqlock covers the `front` store. `present` is a release store after that publish, and an acquire load before a read. A reader that sees `present` 0 does not copy the image. Releasing a leaf clears `present` under the seqlock and punches the three copies.

The responsibility mask is an owner id per leaf in this same file. Simulation writes it. Communication reads an owner id only to wake that worker. The wake bytes live in the queue slab, which communication maps writable. The mask does not.

## Coordinates

World coordinates stay Cartesian. Leaf `(lx, ly)` covers the square whose origin is `(lx * side, ly * side)` and whose side is `side`. A cell `(x, y)` belongs to leaf `ly * leaves_wide + lx` after dividing by `side`. The 9×9 wire snapshot is unchanged: one origin, which may be negative, and 81 cells. A cell with no present leaf is terrain 0 and watermark 0, the same as a cell outside the built map.

## Queue slab

Fd 9 is an array of `leaf_count` action queues. The slot layout is the existing `proto_action_queue`. Leaf `i` is record `i`. Many session threads enqueue. The worker that owns the leaf is the only reader. Session annexes (enter, capability, scan, say) stay on the session in the control region. Results stay on the session.

A command that reaches a leaf the actor has already left completes as a session-local status. Communication resubmits on the leaf the published cell names. That status is not a view result. The client and the agent do not see it.

Worker condition variables sit in this slab, one per worker in the fixed pool. Communication signals the worker named by the mask. The signal and the worker's sleep take that worker's mutex.

## Out of this phase

Columnar branch records, weather, and voxel leaves are not in the scaffold. A later ruleset is another image header, not a mode of MAP6. File descriptors are not written into the control region. The queue slab is not a map slot and is not placed inside the image file.
