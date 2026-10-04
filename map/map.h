/* Map chunk. The cache image and the store image are this layout.
 *
 * Sim is the only writer of cells and objects, in the cache on the
 * fast SSD. Comm reads the cache. The map controller, holding the
 * chunk's exclusive lock, pushes a finished cache image to the store
 * on the large disk and clears DIRTY. valid_through_unix_ns is the
 * time that store image is valid through. Rsync replicates only the
 * store, on this host or a foreign host. The live cache is never
 * rsynced, so a receiver cannot map a torn write. The lock manager
 * and the map controller may be one process or two. The lock covers
 * the push. It does not have to be held for the rsync. There is no
 * second replication message. A chunk is the lock granule and the
 * cache granule.
 *
 * Fog of war is not a field. Hidden units are omitted by comm when it
 * builds a view. An admin tool on the host may map this layout. A
 * player client does not.
 */

#ifndef PROTOCOL_MAP_H
#define PROTOCOL_MAP_H

#include "common.h"

#define PROTO_MAP_MAGIC PROTO_FOURCC('M', 'A', 'P', '1')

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
