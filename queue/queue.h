/* Per-session action queue in the control memfd.
 *
 * The comm thread for that session is the only writer. Sim is the only
 * reader. This is comm's only data write into that region. Comm
 * validates the command before it takes a slot. A full queue increments
 * dropped and the command is refused. Sim pulls a slot and performs it.
 * In the control memfd each queue is proto_control_region.session[i].queue
 * in region/region.h. One session has one writer.
 * docs/architecture/control-region.md.
 *
 * RIGHT and LEFT are the ids ruleset1 advertises.
 * W, A, S, and D are the ids ruleset3, ruleset4, and ruleset5
 * advertise: up, left, down, and right. HARVEST and DEPOSIT are
 * the ids ruleset5 adds. ENTER and LEAVE are written by the
 * communication daemon when a player joins or leaves. They are
 * not ACTIONS ids. actor_id on those slots is the authenticated
 * account. ENTER places an object whose id is
 * PROTO_PLAYER_OBJECT_BASE plus that account. ruleset1 and
 * ruleset3 remove that object on LEAVE. ruleset4 marks it
 * offline and leaves it in the table. ruleset5 destroys it.
 *
 * ruleset5 rejects a move whose destination cell has terrain_id
 * PROTO_TERRAIN_WATER (1) or PROTO_TERRAIN_MOUNTAIN (5). The
 * position does not change. Coast, plains, and forest are
 * walkable. A destination that is not a cell is also rejected.
 */

#ifndef PROTOCOL_QUEUE_H
#define PROTOCOL_QUEUE_H

#include "common.h"

#define PROTO_QUEUE_MAGIC PROTO_FOURCC('Q', 'U', 'E', '1')
#define PROTO_QUEUE_CAP 256u

#define PROTO_ACTION_RIGHT 1u
#define PROTO_ACTION_LEFT 2u
#define PROTO_ACTION_ENTER 3u
#define PROTO_ACTION_LEAVE 4u
#define PROTO_ACTION_W 5u /* up, +y */
#define PROTO_ACTION_A 6u /* left, -x */
#define PROTO_ACTION_S 7u /* down, -y */
#define PROTO_ACTION_D 8u /* right, +x */
#define PROTO_ACTION_HARVEST 9u /* ruleset5, entity in target_id */
#define PROTO_ACTION_DEPOSIT 10u /* ruleset5, storage in target_id */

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
