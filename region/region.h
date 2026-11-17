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
 * does not publish a map after ready. map[i].front_offset is the
 * exception: the simulation stores it under the seqlock after
 * ready. Zero means the base of the mapping.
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
 * Each session is one player. That session's communication thread
 * is the only writer of its queue. The simulation world thread is
 * the only reader. A session mutex is never held together with
 * work_mu. Enqueue takes the session mutex, releases it, then
 * takes work_mu and signals work_cv. The world thread waits on
 * work_cv and only then takes a session mutex.
 * map[i].sequence is a seqlock. An odd value means a publish is
 * in progress. Communication copies one image when the value is
 * even and unchanged across the copy. The copy starts at
 * front_offset. It does not take map[i].lock. The simulation
 * publishes the current Front offset under that same protocol.
 * lock/lock.h is the later store-push claim table. It is not a
 * member of this struct.
 *
 * docs/architecture/control-region.md.
 */

#ifndef PROTOCOL_REGION_H
#define PROTOCOL_REGION_H

#include "common.h"
#include "queue/queue.h"
#include "view/view.h"

#include <stdatomic.h>
#include <stddef.h>
#include <pthread.h>
#include <string.h>

#define PROTO_CONTROL_REGION_MAGIC PROTO_FOURCC('R', 'E', 'G', '1')
#define PROTO_CONTROL_REGION_READY 1u
#define PROTO_CONTROL_REGION_MAP_CAP 8u
/* Fixed table. One session is one queue of PROTO_QUEUE_CAP slots.
 * 64 sessions, each with a scan annex and PROTO_ACTOR_CAP capability
 * annexes, keep the region near 2.7 MiB. Raising the session cap,
 * the actor cap, or the scan annex changes
 * sizeof(struct proto_control_region), so the master, the
 * simulation, and communication must be rebuilt and restarted.
 * Player objects plus the map's own objects must also fit in
 * PROTO_VIEW_MAX_OBJECTS.
 */
#define PROTO_CONTROL_REGION_SESSION_CAP 64u

/* nbytes is the published size of one image in map memfd fd 5+index.
 * sequence is the map seqlock. lock is the map's rwlock. The
 * communication daemon does not take the rwlock to build a view.
 * front_offset is the start of the published image in that memfd.
 * Zero is the base, which is what a single image publishes.
 * The simulation stores it under the seqlock. It is not rewritten
 * as a second nbytes.
 */
typedef struct proto_control_map_slot {
	uint64_t nbytes;
	uint32_t sequence;
	uint32_t reserved1;
	pthread_rwlock_t lock;
	uint64_t front_offset;
} proto_control_map_slot;

/* mu covers queue. data is signaled on enqueue. This version's
 * world thread waits on the region work_cv instead, so one thread
 * can drain every session. space wakes the communication writer.
 * The simulation initializes all three.
 */
/* enter is written by communication under mu when it queues ENTER.
 * Simulation reads it when it applies that slot. It is not part of
 * the 256-slot queue. capability[PROTO_ACTOR_CAP] is one annex per
 * actor for PROTO_ACTION_CAPABILITY. The marker's reserved1 is the
 * annex index. A binary command does not write an annex.
 * nbytes 0 means empty. scan is the cell readout. The world thread
 * writes it after PROTO_ACTION_SCAN. Communication reads it when
 * that result is sent and then clears nbytes.
 */
typedef struct proto_capability {
	uint32_t nbytes;
	uint32_t reserved;
	uint8_t bytes[PROTO_CAPABILITY_MAX];
} proto_capability;

typedef struct proto_control_session {
	pthread_mutex_t mu;
	pthread_cond_t data;
	pthread_cond_t space;
	struct proto_action_queue queue;
	struct proto_enter enter;
	struct proto_capability capability[PROTO_ACTOR_CAP];
	struct proto_scan_text scan;
} proto_control_session;

/* work_mu covers work_pending. work_cv wakes the one simulation
 * world thread. Neither is held while a session mutex is held.
 * paused is 1 while the published tick is paused. The world
 * thread stores it after publish. Communication does not write it.
 * reserved1 is the full-snapshot request. Communication stores 1
 * after PROTO_VIEW_REQUEST_FULL. The world thread exchanges it
 * to 0 before tick close. A 1 makes that publish a full snapshot.
 * The word does not change the region size.
 */
typedef struct proto_control_region {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t ready;
	uint32_t map_count;
	uint32_t reserved1; /* 1 asks for a full snapshot on the next publish */
	uint32_t reserved2;
	struct proto_control_map_slot map[PROTO_CONTROL_REGION_MAP_CAP];
	struct proto_control_session session[PROTO_CONTROL_REGION_SESSION_CAP];
	pthread_mutex_t work_mu;
	pthread_cond_t work_cv;
	uint32_t work_pending;
	uint32_t paused;
} proto_control_region;

_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('C', 'T', 'L', '1'),
	       "distinct from CTL1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('V', 'E', 'W', '1'),
	       "distinct from VEW1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('L', 'G', 'N', '1'),
	       "distinct from LGN1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('M', 'A', 'P', '1'),
	       "distinct from MAP1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('M', 'A', 'P', '2'),
	       "distinct from MAP2");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('O', 'B', 'J', '1'),
	       "distinct from OBJ1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('M', 'A', 'P', '5'),
	       "distinct from MAP5");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('O', 'B', 'J', '5'),
	       "distinct from OBJ5");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('L', 'C', 'K', '1'),
	       "distinct from LCK1");
_Static_assert(PROTO_CONTROL_REGION_MAGIC != PROTO_FOURCC('Q', 'U', 'E', '1'),
	       "distinct from QUE1");
_Static_assert(sizeof(uint32_t) == 4u, "ready is a 4-byte word");
_Static_assert(offsetof(struct proto_control_region, ready) == 8u, "ready");
_Static_assert(offsetof(struct proto_control_region, map_count) == 12u,
	       "map_count");
_Static_assert(offsetof(struct proto_control_region, map) == 24u, "map slots");
_Static_assert(sizeof(struct proto_control_map_slot) == 80u, "map slot");
_Static_assert(offsetof(struct proto_control_map_slot, sequence) == 8u,
	       "map sequence");
_Static_assert(offsetof(struct proto_control_map_slot, lock) == 16u, "map lock");
_Static_assert(offsetof(struct proto_control_map_slot, front_offset) == 72u,
	       "front offset");
_Static_assert(offsetof(struct proto_control_region, session) == 664u, "session");
_Static_assert(offsetof(struct proto_control_session, mu) == 0u, "session mutex");
_Static_assert(offsetof(struct proto_control_session, data) == 40u, "session data");
_Static_assert(offsetof(struct proto_control_session, space) == 88u,
	       "session space");
_Static_assert(offsetof(struct proto_control_session, queue) == 136u,
	       "session queue");
_Static_assert(sizeof(struct proto_capability) == 1032u, "capability annex");
_Static_assert(sizeof(struct proto_scan_text) == 1040u, "scan annex");
_Static_assert(sizeof(struct proto_control_session) == 44480u, "session size");
_Static_assert(offsetof(struct proto_control_session, enter) == 26800u, "enter annex");
_Static_assert(offsetof(struct proto_control_session, capability) == 26928u,
	       "capability annex");
_Static_assert(offsetof(struct proto_control_session, scan) == 43440u, "scan annex");
_Static_assert(offsetof(struct proto_control_region, work_mu) == 2847384u,
	       "work mutex");
_Static_assert(offsetof(struct proto_control_region, paused) == 2847476u, "paused");
_Static_assert(sizeof(struct proto_control_region) == 2847480u, "region size");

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

/* Simulation only. Leaves ready at 0. Initializes every map lock,
 * every session, and the work wake, and sets map_count. Returns 0,
 * or -1 if a lock cannot be initialized. The region is not
 * published on -1.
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
	uint32_t session_mu = 0;
	uint32_t session_data = 0;
	uint32_t session_space = 0;
	uint32_t maps_inited = 0;
	int work_mu = 0;
	int work_cv = 0;
	int rc = -1;

	if (region == NULL || map_count > PROTO_CONTROL_REGION_MAP_CAP)
		return -1;
	memset(region, 0, sizeof *region);
	region->magic = PROTO_CONTROL_REGION_MAGIC;
	region->version = (uint16_t)PROTO_LAYOUT_VERSION;
	region->map_count = map_count;
	for (i = 0; i < PROTO_CONTROL_REGION_SESSION_CAP; i++) {
		region->session[i].queue.magic = PROTO_QUEUE_MAGIC;
		region->session[i].queue.version = (uint16_t)PROTO_LAYOUT_VERSION;
		region->session[i].queue.capacity = PROTO_QUEUE_CAP;
	}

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

	for (i = 0; i < PROTO_CONTROL_REGION_SESSION_CAP; i++) {
		if (pthread_mutex_init(&region->session[i].mu, &mattr) != 0)
			goto out;
		session_mu++;
		if (pthread_cond_init(&region->session[i].data, &cattr) != 0)
			goto out;
		session_data++;
		if (pthread_cond_init(&region->session[i].space, &cattr) != 0)
			goto out;
		session_space++;
	}
	if (pthread_mutex_init(&region->work_mu, &mattr) != 0)
		goto out;
	work_mu = 1;
	if (pthread_cond_init(&region->work_cv, &cattr) != 0)
		goto out;
	work_cv = 1;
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
		if (work_cv)
			pthread_cond_destroy(&region->work_cv);
		if (work_mu)
			pthread_mutex_destroy(&region->work_mu);
		while (session_space > 0) {
			session_space--;
			pthread_cond_destroy(&region->session[session_space].space);
		}
		while (session_data > 0) {
			session_data--;
			pthread_cond_destroy(&region->session[session_data].data);
		}
		while (session_mu > 0) {
			session_mu--;
			pthread_mutex_destroy(&region->session[session_mu].mu);
		}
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
