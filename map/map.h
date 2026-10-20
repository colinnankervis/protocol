/* Map chunk. The live cache image in the memfd that communication
 * copies is one concatenated image: this header, then the cells,
 * then the objects. ruleset4 keeps the cells and the objects in
 * two files and reassembles that image on load.
 *
 * PROTO_MAP_MAGIC is MAP1. ruleset1 and ruleset3 require it, and
 * their version field is PROTO_LAYOUT_VERSION (1). A version-1
 * file stores 12-byte cells (PROTO_MAP_CELL_V1_SIZE). On that
 * image, object_count objects follow the cells.
 *
 * PROTO_MAP2_MAGIC is MAP2, the cells-only file ruleset4 loads.
 * Its version field is PROTO_MAP_VERSION (2) because proto_map_cell
 * carries a flags word. The word after cell_count is reserved and
 * zero on that file. No object array follows the cells. The sibling
 * file is PROTO_OBJ_MAGIC (OBJ1), version PROTO_OBJ_VERSION (1):
 * a proto_object_chunk and then object_count proto_map_object
 * records. The live ruleset4 cache is still the concatenated
 * image, with magic MAP2. It reuses the reserved word as the live
 * object count so a view copy can find those objects.
 *
 * The simulation is the only writer of cells and objects. The
 * communication daemon reads the cache. It copies one image when
 * the map seqlock is even and unchanged across the copy. The copy
 * starts at the published front_offset. It does not take the chunk
 * lock to build a view.
 *
 * ruleset4 keeps three copies of that image in the map memfd
 * (Front, Back, Flush). The published nbytes is one copy.
 * front_offset selects it. The flush thread writes the objects to
 * a temporary sibling, fsyncs, and renames it over the OBJ1 file.
 * It does not rewrite the MAP2 cells file. It then clears
 * PROTO_MAP_DIRTY and sets valid_through_unix_ns on the cache.
 * MySQL is not on that path. The later store-push claim table is
 * lock/lock.h. This cut does not take it. There is no map process
 * and no lock process.
 * docs/architecture/control-region.md and
 * docs/architecture/ruleset.md.
 *
 * Fog of war is not a field. Hidden units are omitted by the
 * communication daemon when it builds a view. An admin tool on the
 * simulation host may map this layout. A player client does not.
 */

#ifndef PROTOCOL_MAP_H
#define PROTOCOL_MAP_H

#include "common.h"

#include <stddef.h>

#define PROTO_MAP_MAGIC PROTO_FOURCC('M', 'A', 'P', '1')

/* Cells-only ruleset4 map. Not accepted by ruleset1 or ruleset3. */
#define PROTO_MAP2_MAGIC PROTO_FOURCC('M', 'A', 'P', '2')

/* Sibling object file beside a MAP2 map. */
#define PROTO_OBJ_MAGIC PROTO_FOURCC('O', 'B', 'J', '1')

/* Object-file version. Independent of PROTO_LAYOUT_VERSION. */
#define PROTO_OBJ_VERSION 1u

/* Chunk version for an image whose cells carry flags. The shared
 * layout version in common.h stays 1.
 */
#define PROTO_MAP_VERSION 2u

/* A version-1 cell is x, y, material_id and has no flags word. */
#define PROTO_MAP_CELL_V1_SIZE 12u

/* A player object's id is this base plus the account id. Objects
 * stored in a map file use ids below the base, so a player cannot
 * take over a scenery object.
 */
#define PROTO_PLAYER_OBJECT_BASE (1ull << 32)

enum proto_map_flags {
	PROTO_MAP_DIRTY = 1u << 0
};

/* Player objects (id >= PROTO_PLAYER_OBJECT_BASE) use this.
 * Scenery and decoration ignore it in this cut. The bit means the
 * player has left and the object stays at its saved coordinates.
 */
#define PROTO_MAP_OBJECT_OFFLINE (1u << 0)

typedef struct proto_map_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	int32_t chunk_x;
	int32_t chunk_y;
	uint32_t shard_id;
	uint32_t flags;
	uint64_t generation;
	uint32_t cell_count;
	/* MAP1: how many proto_map_object records follow the cells.
	 * MAP2 on disk: reserved, and the value is zero. The ruleset4
	 * cache reuses object_count as the live object count.
	 */
	union {
		uint32_t object_count;
		uint32_t objects_reserved;
	};
	uint64_t valid_through_unix_ns;
} proto_map_chunk;

/* Follows the chunk header, cell_count times. flags holds inherent
 * cell properties. Zero means none. A later property uses this word
 * instead of growing the record again.
 */
typedef struct proto_map_cell {
	int32_t x;
	int32_t y;
	uint32_t material_id;
	uint32_t flags;
} proto_map_cell;

/* Follows the cells, object_count times. flags is the same width as
 * the old reserved word, so an older object record still parses.
 */
typedef struct proto_map_object {
	uint64_t object_id;
	int32_t x;
	int32_t y;
	uint32_t designation_id;
	uint32_t flags;
} proto_map_object;

/* OBJ1 sibling. object_count proto_map_object records follow.
 * generation is this file's own counter.
 */
typedef struct proto_object_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t object_count;
	uint32_t generation;
	uint32_t reserved1;
	uint32_t reserved2;
} proto_object_chunk;

_Static_assert(sizeof(struct proto_map_chunk) == 48u, "map chunk header");
_Static_assert(sizeof(struct proto_map_cell) == 16u, "map cell");
_Static_assert(PROTO_MAP_CELL_V1_SIZE == 12u, "version-1 cell");
_Static_assert(sizeof(struct proto_map_object) == 24u, "map object");
_Static_assert(sizeof(struct proto_object_chunk) == 24u, "object chunk");
_Static_assert(offsetof(struct proto_map_cell, flags) == 12u, "cell flags");
_Static_assert(offsetof(struct proto_map_object, flags) == 20u, "object flags");
_Static_assert(offsetof(struct proto_map_chunk, object_count) == 36u, "count word");
_Static_assert(offsetof(struct proto_object_chunk, object_count) == 8u, "obj count");
_Static_assert(offsetof(struct proto_object_chunk, generation) == 12u, "obj generation");
_Static_assert(PROTO_MAP2_MAGIC != PROTO_MAP_MAGIC, "MAP2 is not MAP1");
_Static_assert(PROTO_OBJ_MAGIC != PROTO_MAP_MAGIC, "OBJ1 is not MAP1");
_Static_assert(PROTO_OBJ_MAGIC != PROTO_MAP2_MAGIC, "OBJ1 is not MAP2");

#endif
