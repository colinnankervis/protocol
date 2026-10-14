/* Control memfd shared by one simulation process and one
 * communication process. This is not the PHP listener record.
 * That record is control/control.h.
 *
 * The master allocates the memfd and does not map it. The
 * simulation calls proto_control_region_init, writes each live
 * map's nbytes, and then proto_control_region_publish. The
 * communication daemon calls proto_control_region_observe and
 * starts no connection thread before the result is
 * PROTO_CONTROL_REGION_READY.
 *
 * ready is a plain uint32_t. Publish is a store-release and
 * observe is an acquire-load, both on that address. magic,
 * version, map_count, and map[i].nbytes for i < map_count are
 * written before publish and are not written again. This version
 * does not publish a map after ready.
 *
 * The locks are process-shared pthread objects in this mapping.
 * They are the host ABI, not a wire layout, and they are never
 * sent to a client. Both processes are the same machine and the
 * same libc. This header is compiled with _GNU_SOURCE, as the
 * server pair is.
 *
 * map[i] is the map memfd passed as fd 5+i. nbytes is the size
 * the simulation published. The communication daemon reads that
 * image by generation. It does not take map[i].lock.
 *
 * session[0] is the one live session this version holds. The
 * communication thread is the only writer of its queue. The
 * simulation is the only reader. Both take session[0].mu.
 * lock/lock.h is the later store-push claim table. It is not a
 * member of this struct.
 *
 * docs/architecture/control-region.md.
 */

#ifndef PROTOCOL_REGION_H
#define PROTOCOL_REGION_H

#include "common.h"
#include "queue/queue.h"

#include <stdatomic.h>
#include <stddef.h>
#include <pthread.h>
#include <string.h>

#define PROTO_CONTROL_REGION_MAGIC PROTO_FOURCC('R', 'E', 'G', '1')
#define PROTO_CONTROL_REGION_READY 1u
#define PROTO_CONTROL_REGION_MAP_CAP 8u
#define PROTO_CONTROL_REGION_SESSION_CAP 1u

/* nbytes is the published size of map memfd fd 5+index.
 * lock is the map's rwlock. The communication daemon does not
 * take it to build a view.
 */
typedef struct proto_control_map_slot {
	uint64_t nbytes;
	uint32_t reserved0;
	uint32_t reserved1;
	pthread_rwlock_t lock;
} proto_control_map_slot;

/* mu covers queue. data wakes the simulation reader. space wakes
 * the communication writer. The simulation initializes all three.
 */
typedef struct proto_control_session {
	pthread_mutex_t mu;
	pthread_cond_t data;
	pthread_cond_t space;
	struct proto_action_queue queue;
} proto_control_session;

typedef struct proto_control_region {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t ready;
	uint32_t map_count;
	uint32_t reserved1;
	uint32_t reserved2;
	struct proto_control_map_slot map[PROTO_CONTROL_REGION_MAP_CAP];
	struct proto_control_session session[PROTO_CONTROL_REGION_SESSION_CAP];
} proto_control_region;

_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('C', 'T', 'L', '1'),
	       "distinct from CTL1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('V', 'E', 'W', '1'),
	       "distinct from VEW1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('L', 'G', 'N', '1'),
	       "distinct from LGN1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('M', 'A', 'P', '1'),
	       "distinct from MAP1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('L', 'C', 'K', '1'),
	       "distinct from LCK1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('Q', 'U', 'E', '1'),
	       "distinct from QUE1");
_Static_assert(sizeof(uint32_t) == 4u, "ready is a 4-byte word");
_Static_assert(offsetof(struct proto_control_region, ready) == 8u, "ready");
_Static_assert(offsetof(struct proto_control_region, map_count) == 12u,
	       "map_count");
_Static_assert(offsetof(struct proto_control_region, map) == 24u, "map slots");
_Static_assert(sizeof(struct proto_control_map_slot) == 72u, "map slot");
_Static_assert(offsetof(struct proto_control_map_slot, lock) == 16u, "map lock");
_Static_assert(offsetof(struct proto_control_region, session) == 600u, "session");
_Static_assert(offsetof(struct proto_control_session, mu) == 0u, "session mutex");
_Static_assert(offsetof(struct proto_control_session, data) == 40u, "session data");
_Static_assert(offsetof(struct proto_control_session, space) == 88u,
	       "session space");
_Static_assert(offsetof(struct proto_control_session, queue) == 136u,
	       "session queue");
_Static_assert(sizeof(struct proto_control_region) == 11008u, "region size");

static inline void proto_control_region_publish(struct proto_control_region *region)
{
	atomic_store_explicit((_Atomic uint32_t *)&region->ready,
			      PROTO_CONTROL_REGION_READY, memory_order_release);
}

static inline uint32_t proto_control_region_observe(
	const struct proto_control_region *region)
{
	return atomic_load_explicit((const _Atomic uint32_t *)&region->ready,
				    memory_order_acquire);
}

/* Simulation only. Leaves ready at 0. Initializes every map lock
 * and the one session, and sets map_count. Returns 0, or -1 if a
 * lock cannot be initialized. The region is not published on -1.
 */
static inline int proto_control_region_init(struct proto_control_region *region,
					    uint32_t map_count)
{
	pthread_mutexattr_t mattr;
	pthread_condattr_t cattr;
	pthread_rwlockattr_t rattr;
	uint32_t i;
	int have_mattr = 0;
	int have_cattr = 0;
	int have_rattr = 0;
	int session_mu = 0;
	int session_data = 0;
	int session_space = 0;
	uint32_t maps_inited = 0;
	int rc = -1;

	if (region == NULL || map_count > PROTO_CONTROL_REGION_MAP_CAP)
		return -1;
	memset(region, 0, sizeof *region);
	region->magic = PROTO_CONTROL_REGION_MAGIC;
	region->version = (uint16_t)PROTO_LAYOUT_VERSION;
	region->map_count = map_count;
	region->session[0].queue.magic = PROTO_QUEUE_MAGIC;
	region->session[0].queue.version = (uint16_t)PROTO_LAYOUT_VERSION;
	region->session[0].queue.capacity = PROTO_QUEUE_CAP;

	if (pthread_mutexattr_init(&mattr) != 0)
		goto out;
	have_mattr = 1;
	if (pthread_mutexattr_setpshared(&mattr, PTHREAD_PROCESS_SHARED) != 0)
		goto out;
	if (pthread_condattr_init(&cattr) != 0)
		goto out;
	have_cattr = 1;
	if (pthread_condattr_setpshared(&cattr, PTHREAD_PROCESS_SHARED) != 0)
		goto out;
	if (pthread_rwlockattr_init(&rattr) != 0)
		goto out;
	have_rattr = 1;
	if (pthread_rwlockattr_setpshared(&rattr, PTHREAD_PROCESS_SHARED) != 0)
		goto out;

	if (pthread_mutex_init(&region->session[0].mu, &mattr) != 0)
		goto out;
	session_mu = 1;
	if (pthread_cond_init(&region->session[0].data, &cattr) != 0)
		goto out;
	session_data = 1;
	if (pthread_cond_init(&region->session[0].space, &cattr) != 0)
		goto out;
	session_space = 1;
	for (i = 0; i < PROTO_CONTROL_REGION_MAP_CAP; i++) {
		if (pthread_rwlock_init(&region->map[i].lock, &rattr) != 0)
			goto out;
		maps_inited++;
	}
	rc = 0;

out:
	if (rc != 0) {
		while (maps_inited > 0) {
			maps_inited--;
			pthread_rwlock_destroy(&region->map[maps_inited].lock);
		}
		if (session_space)
			pthread_cond_destroy(&region->session[0].space);
		if (session_data)
			pthread_cond_destroy(&region->session[0].data);
		if (session_mu)
			pthread_mutex_destroy(&region->session[0].mu);
		memset(region, 0, sizeof *region);
	}
	if (have_rattr)
		pthread_rwlockattr_destroy(&rattr);
	if (have_cattr)
		pthread_condattr_destroy(&cattr);
	if (have_mattr)
		pthread_mutexattr_destroy(&mattr);
	return rc;
}

#endif
