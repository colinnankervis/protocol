/* Map chunk. The cache image and the store image are this layout.
 *
 * The simulation is the only writer of cells and objects. The
 * communication daemon reads the cache. It copies a chunk when
 * generation is the same at the start of the copy and at the end.
 * It does not take the chunk lock to build a view.
 *
 * The map manager is a thread inside the simulation. Holding the
 * chunk's exclusive lock, it pushes a finished cache image to the
 * store and clears DIRTY. valid_through_unix_ns is the time that
 * store image is valid through. The pair reaches ready without that
 * thread. Rsync replicates only the store. The live cache is never
 * rsynced, so a receiver cannot map a torn write. The exclusive lock
 * covers the push. It does not cover the rsync. There is no second
 * replication message. A chunk is the lock granule and the cache
 * granule.
 *
 * The map's rwlock is proto_control_map_slot.lock in
 * region/region.h. The simulation initializes it. The lock manager
 * is that API. There is no map process and no lock process.
 * docs/architecture/control-region.md.
 *
 * Fog of war is not a field. Hidden units are omitted by the
 * communication daemon when it builds a view. An admin tool on the
 * simulation host may map this layout. A player client does not.
 */

#ifndef PROTOCOL_MAP_H
#define PROTOCOL_MAP_H

#include "common.h"

#define PROTO_MAP_MAGIC PROTO_FOURCC('M', 'A', 'P', '1')

/* A player object's id is this base plus the account id. Objects
 * stored in a map file use ids below the base, so a player cannot
 * take over a scenery object.
 */
#define PROTO_PLAYER_OBJECT_BASE (1ull << 32)

enum proto_map_flags {
	PROTO_MAP_DIRTY = 1u << 0
};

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
	uint32_t object_count;
	uint64_t valid_through_unix_ns;
} proto_map_chunk;

/* Follows the chunk header, cell_count times. */
typedef struct proto_map_cell {
	int32_t x;
	int32_t y;
	uint32_t material_id;
} proto_map_cell;

/* Follows the cells, object_count times. */
typedef struct proto_map_object {
	uint64_t object_id;
	int32_t x;
	int32_t y;
	uint32_t designation_id;
	uint32_t reserved;
} proto_map_object;

#endif
