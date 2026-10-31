/* Raw game key on the communication daemon's public port.
 *
 * One proto_frame, then proto_login_key. The client does not send a
 * database name, a role, an account id, or a game id. The port
 * already selected the game. This magic is not CTL1 and not VEW1,
 * so a login cannot parse as a control opcode or a view message.
 *
 * Type 1 is a player key. The communication daemon matches
 * active_player. Type 2 is an agent key. It matches that game's
 * agent table and skips expiry. Type 3 is a family key. It matches
 * that game's family table and skips expiry. The payload is the
 * same 32 raw key bytes either way.
 * A bad key, an expired player row, or a failed membership re-read
 * closes the socket. There is no error record in this header.
 *
 * On success the daemon speaks next with a view HELLO. That layout
 * stays in view/view.h. The fill is docs/architecture/login.md.
 */

#ifndef PROTOCOL_LOGIN_H
#define PROTOCOL_LOGIN_H

#include "common.h"

#define PROTO_LOGIN_MAGIC PROTO_FOURCC('L', 'G', 'N', '1')

enum proto_login_type {
	PROTO_LOGIN_KEY = 1,
	PROTO_LOGIN_AGENT = 2,
	PROTO_LOGIN_AGENT_FAMILY = 3
};

/* 32 raw key bytes. Nothing else follows them. */
typedef struct proto_login_key {
	uint8_t key[PROTO_TOKEN_BYTES];
} proto_login_key;

_Static_assert(PROTO_TOKEN_BYTES == 32u, "login payload is 32 bytes");
_Static_assert(sizeof(struct proto_login_key) == 32, "login payload is 32 bytes");
_Static_assert(PROTO_LOGIN_KEY == 1, "login type is 1");
_Static_assert(PROTO_LOGIN_AGENT == 2, "agent login type is 2");
_Static_assert(PROTO_LOGIN_AGENT_FAMILY == 3, "family login type is 3");
_Static_assert(PROTO_LOGIN_MAGIC != PROTO_FOURCC('C', 'T', 'L', '1'), "distinct from CTL1");
_Static_assert(PROTO_LOGIN_MAGIC != PROTO_FOURCC('V', 'E', 'W', '1'), "distinct from VEW1");

#endif
