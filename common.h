/* Shared layout rules for every schema under protocol/.
 *
 * A file in this tree is a schema. The server, client, agent, and
 * historian repositories implement these records. They do not define
 * a second copy.
 *
 * Multi-byte fields are little-endian. Structs use natural alignment,
 * not packing. Fixed-width integers only, so the sizes stay the same
 * on both sides of a process boundary.
 */

#ifndef PROTOCOL_COMMON_H
#define PROTOCOL_COMMON_H

#include <stdint.h>

#define PROTO_LAYOUT_VERSION 1u

#define PROTO_FOURCC(a, b, c, d)                                              \
	((uint32_t)(unsigned char)(a) | ((uint32_t)(unsigned char)(b) << 8) | \
	 ((uint32_t)(unsigned char)(c) << 16) |                               \
	 ((uint32_t)(unsigned char)(d) << 24))

/* Wire actor id for an agent session. agent.id is added to this base
 * so it cannot collide with a core.users id. The sum stays below
 * 1<<32, which is PROTO_PLAYER_OBJECT_BASE.
 */
#define PROTO_AGENT_ACTOR_BASE (1ull << 31)
/* Family session ids sit below the agent band and above any
 * core.users id the login path accepts. family.id is added to
 * this base. The sum must stay below PROTO_AGENT_ACTOR_BASE.
 */
#define PROTO_FAMILY_ACTOR_BASE (1ull << 30)
_Static_assert(PROTO_AGENT_ACTOR_BASE > 0, "agent actor base");
_Static_assert(PROTO_FAMILY_ACTOR_BASE > 0, "family actor base");
_Static_assert(PROTO_FAMILY_ACTOR_BASE < PROTO_AGENT_ACTOR_BASE, "family band below agents");
_Static_assert(PROTO_AGENT_ACTOR_BASE < (1ull << 32), "agent actor base below player object base");

/* Who can hold a token. The password stays in the historian. */
enum proto_account_kind {
	PROTO_ACCOUNT_DBA = 1,
	PROTO_ACCOUNT_GAME_MASTER = 2,
	PROTO_ACCOUNT_PLAYER = 3,
	PROTO_ACCOUNT_AGENT = 4,
	PROTO_ACCOUNT_FAMILY = 5
};

/* Processes that write a log record. */
enum proto_log_source {
	PROTO_SRC_MASTER = 1,
	PROTO_SRC_SIM = 2,
	PROTO_SRC_COMM = 3,
	PROTO_SRC_MAP = 4,
	PROTO_SRC_LOCK = 5,
	PROTO_SRC_AGENT_RUN = 6,
	PROTO_SRC_AGENT_TRAIN = 7,
	PROTO_SRC_HISTORIAN = 8
};

/* Opens a socket message. nbytes is the payload after this frame. */
typedef struct proto_frame {
	uint32_t magic;
	uint16_t version;
	uint16_t type;
	uint32_t nbytes;
	uint32_t reserved;
} proto_frame;

#define PROTO_USERNAME_MAX 32u
#define PROTO_TOKEN_BYTES 32u

typedef struct proto_token {
	uint8_t bytes[PROTO_TOKEN_BYTES];
	uint64_t account_id;
	uint16_t kind; /* proto_account_kind */
	uint16_t reserved0;
	uint32_t reserved1;
	uint64_t expires_unix;
} proto_token;

#endif
