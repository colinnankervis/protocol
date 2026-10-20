/* Client-agnostic view stream. Socket messages, each one a proto_frame
 * with PROTO_VIEW_MAGIC followed by the payload named here.
 *
 * Comm sends the same information to a text client, a GUI client, the
 * small agent client, and agent/run. Fog of war has already been
 * applied: a hidden unit is absent, not flagged. A graphic hint is
 * optional. The client decides how to draw. No art and no textures
 * travel in this stream.
 *
 * A command's action_id must be one of the ids from the latest ACTIONS
 * message. Comm checks that, and checks the framing, before the slot
 * is written to the action queue. Flood refusal is comm's job; the
 * schema only names the reject reason.
 *
 * PROTO_VIEW_HEARTBEAT is an empty frame. nbytes is 0 and there is
 * no payload struct. The client may send it after the view HELLO.
 * Comm treats it as activity. It is not a command and it is not an
 * ACTIONS id. A malformed frame is refused like any other.
 *
 * After the first observation, comm may send SNAPSHOT and ACTIONS
 * again when the published map generation changes. A heartbeat is
 * not a request for that observation, and it gets no reply.
 * The snapshot header carries ruleset_id. HELLO does not.
 * docs/architecture/ruleset.md.
 */

#ifndef PROTOCOL_VIEW_H
#define PROTOCOL_VIEW_H

#include "map/map.h"
#include "queue/queue.h"

#define PROTO_VIEW_MAGIC PROTO_FOURCC('V', 'E', 'W', '1')

#define PROTO_VIEW_MAX_CELLS 256u
#define PROTO_VIEW_MAX_OBJECTS 128u
#define PROTO_VIEW_MAX_ACTIONS 64u

enum proto_view_type {
	PROTO_VIEW_HELLO = 1,
	PROTO_VIEW_SNAPSHOT = 2,
	PROTO_VIEW_ACTIONS = 3,
	PROTO_VIEW_HINT = 4,
	PROTO_VIEW_COMMAND = 5,
	PROTO_VIEW_REJECT = 6,
	PROTO_VIEW_HEARTBEAT = 7
};

enum proto_view_flags {
	PROTO_VIEW_MORE = 1u << 0 /* another snapshot follows */
};

enum proto_view_reject {
	PROTO_VIEW_REJECT_BAD_TOKEN = 1,
	PROTO_VIEW_REJECT_NOT_ALLOWED = 2,
	PROTO_VIEW_REJECT_FLOOD = 3,
	PROTO_VIEW_REJECT_BAD_FIELD = 4,
	PROTO_VIEW_REJECT_QUEUE_FULL = 5
};

/* Comm sends this after it accepts the login key. The client does
 * not send it, and this record is not the first message on the
 * port. token.bytes are zero. The fill is docs/architecture/login.md.
 * The login frame is login/login.h.
 */
typedef struct proto_view_hello {
	proto_token token;
	uint64_t game_id;
} proto_view_hello;

/* cell_count proto_map_cell records follow, then object_count
 * proto_map_object records. Counts stay within the MAX_ constants.
 * A cell has a flags word (map version 2). An object's flags word
 * is the old reserved word. ruleset_id is the small id of the
 * ruleset that produced the observation. 0 names none. 1 is
 * ruleset1. 3 is ruleset3. 4 is ruleset4. PROTO_VIEW_MORE means
 * the view continues in the next snapshot, which carries the same
 * ruleset_id. HELLO does not carry this id.
 */
typedef struct proto_view_snapshot {
	uint64_t generation;
	uint32_t shard_id;
	uint32_t flags;
	uint32_t cell_count;
	uint32_t object_count;
	uint32_t ruleset_id;
	uint32_t reserved;
} proto_view_snapshot;

/* count uint16_t action ids follow, then pad to 4 bytes. */
typedef struct proto_view_actions {
	uint32_t count;
	uint32_t reserved;
} proto_view_actions;

typedef struct proto_view_hint {
	uint32_t hint_id;
	uint32_t reserved;
} proto_view_hint;

/* Client sends seq as 0. Comm assigns seq when it queues the slot. */
typedef struct proto_view_command {
	proto_action action;
} proto_view_command;

typedef struct proto_view_rejection {
	uint16_t reason; /* proto_view_reject */
	uint16_t reserved;
	uint32_t action_id;
} proto_view_rejection;

#endif
