/* Binding of one map chunk to one lock in the lock process's pool.
 *
 * The lock process creates a pool of operating-system mutexes and
 * semaphores and reuses them. Callers do not see the operating-system
 * handle. They see pool_index. Sim asks for PROTO_LOCK_EXCLUSIVE on a
 * chunk it will edit. Comm asks for PROTO_LOCK_SHARED on a chunk it
 * will read. The claim table is the schema. The pool lives in the
 * lock process.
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
