/* How a session moves onto a comm thread.
 *
 * JOIN is the Door. The historian has authenticated the account and
 * hands this record to the game master. The master places the player
 * or agent in the simulation and starts the comm thread for that
 * session.
 *
 * SHARD is a boundary crossing. from_shard and to_shard name the two
 * hosts. The same token travels with the account. The layout does not
 * describe the border rule. It describes the record the masters exchange.
 */

#ifndef PROTOCOL_HANDOFF_H
#define PROTOCOL_HANDOFF_H

#include "common.h"

#define PROTO_HANDOFF_MAGIC PROTO_FOURCC('H', 'N', 'D', '1')

enum proto_handoff_type {
	PROTO_HANDOFF_JOIN = 1,
	PROTO_HANDOFF_SHARD = 2
};

enum proto_addr_family {
	PROTO_ADDR_IPV4 = 4,
	PROTO_ADDR_IPV6 = 6
};

typedef struct proto_handoff {
	uint32_t magic;
	uint16_t version;
	uint16_t type; /* proto_handoff_type */
	uint64_t game_id;
	uint32_t from_shard;
	uint32_t to_shard;
	uint16_t comm_port;
	uint16_t addr_family; /* proto_addr_family */
	uint8_t comm_addr[16];
	uint32_t reserved;
	proto_token token;
} proto_handoff;

#endif
