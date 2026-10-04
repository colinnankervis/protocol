/* Vocabulary of a simulation event.
 *
 * The timeline, the spurious schedule, the continuous schedule, and
 * the actor schedule all run inside sim. No other process writes this
 * record. Sim logs an event it ran with proto_log_record and this kind.
 * Actor work arrives on the action queue; sim may then record it as
 * PROTO_SCHED_ACTOR.
 */

#ifndef PROTOCOL_SCHEDULE_H
#define PROTOCOL_SCHEDULE_H

#include "common.h"

#define PROTO_SCHEDULE_MAGIC PROTO_FOURCC('S', 'C', 'H', '1')

enum proto_schedule_kind {
	PROTO_SCHED_SPURIOUS = 1,
	PROTO_SCHED_CONTINUOUS = 2,
	PROTO_SCHED_ACTOR = 3
};

typedef struct proto_schedule_event {
	uint32_t magic;
	uint16_t version;
	uint16_t kind; /* proto_schedule_kind */
	uint64_t event_id;
	uint64_t due_tick;
	uint64_t actor_id;
	uint64_t target_id;
	uint16_t action_id;
	uint16_t reserved0;
	int32_t x;
	int32_t y;
	uint32_t reserved1;
} proto_schedule_event;

#endif
