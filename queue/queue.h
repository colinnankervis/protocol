/* Per-session action queue in the control memfd.
 *
 * The comm thread for that session is the only writer. Sim is the only
 * reader. This is comm's only data write into that region. Comm
 * validates the command before it takes a slot. A full queue increments
 * dropped and the command is refused. Sim pulls a slot and performs it.
 * In the control memfd this queue is proto_control_region.session[0].queue
 * in region/region.h. This version has one session.
 * docs/architecture/control-region.md.
 */

#ifndef PROTOCOL_QUEUE_H
#define PROTOCOL_QUEUE_H

#include "common.h"

#define PROTO_QUEUE_MAGIC PROTO_FOURCC('Q', 'U', 'E', '1')
#define PROTO_QUEUE_CAP 256u

typedef struct proto_action {
	uint64_t seq;
	uint64_t actor_id;
	uint16_t action_id;
	uint16_t reserved0;
	uint32_t reserved1;
	int32_t x;
	int32_t y;
	uint64_t target_id;
} proto_action;

typedef struct proto_action_queue {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint64_t session_id;
	uint32_t capacity; /* PROTO_QUEUE_CAP */
	uint32_t dropped;
	uint32_t write_index; /* comm thread */
	uint32_t read_index; /* sim */
	proto_action slot[PROTO_QUEUE_CAP];
} proto_action_queue;

#endif
