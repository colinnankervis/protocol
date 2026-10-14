/* Claim table for the store-push lock pool.
 *
 * The pool is a fixed set of process-shared locks in the control
 * memfd. The simulation initializes the pool once. A caller sees
 * pool_index. The pool is only as large as the pushes in flight.
 * The map manager, a thread inside the simulation, checks a slot
 * out, holds PROTO_LOCK_EXCLUSIVE for one chunk while it pushes the
 * cache to the store, and returns the slot when DIRTY is cleared.
 *
 * PROTO_LOCK_SHARED is not how the communication daemon reads the
 * cache. That read uses proto_map_chunk.generation. The ready word,
 * the action queue, and one rwlock per map slot are
 * proto_control_region in region/region.h. They are not rows in
 * this table. This claim table is not a member of that struct.
 *
 * There is no lock process. The lock manager is the API both
 * children include. docs/architecture/control-region.md.
 */

#ifndef PROTOCOL_LOCK_H
#define PROTOCOL_LOCK_H

#include "common.h"

#define PROTO_LOCK_MAGIC PROTO_FOURCC('L', 'C', 'K', '1')

enum proto_lock_mode {
	PROTO_LOCK_SHARED = 1,
	PROTO_LOCK_EXCLUSIVE = 2
};

typedef struct proto_lock_claim {
	int32_t chunk_x;
	int32_t chunk_y;
	uint32_t pool_index;
	uint16_t mode; /* proto_lock_mode */
	uint16_t reserved;
	uint32_t holder_id;
	uint32_t reserved1;
} proto_lock_claim;

typedef struct proto_lock_table {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved;
	uint32_t capacity;
	uint32_t used;
	uint32_t pool_size;
	uint32_t reserved1;
} proto_lock_table;

/* proto_lock_claim[capacity] follows the table header. */

#endif
