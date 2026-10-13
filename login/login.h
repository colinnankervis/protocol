/* Raw game key on the communication daemon's public port.
 *
 * One proto_frame, then proto_login_key. The client does not send a
 * database name, a role, an account id, or a game id. The port
 * already selected the game. This magic is not CTL1 and not VEW1,
 * so a login cannot parse as a control opcode or a view message.
 *
 * A bad key, an expired row, or a failed membership re-read closes
 * the socket. There is no error record in this header.
 *
 * On success the daemon speaks next with a view HELLO. That layout
 * stays in view/view.h. The fill is docs/architecture/login.md.
 */

#ifndef PROTOCOL_LOGIN_H
#define PROTOCOL_LOGIN_H

#include "common.h"

#define PROTO_LOGIN_MAGIC PROTO_FOURCC('L', 'G', 'N', '1')

enum proto_login_type {
	PROTO_LOGIN_KEY = 1
};

/* 32 raw key bytes. Nothing else follows them. */
typedef struct proto_login_key {
	uint8_t key[PROTO_TOKEN_BYTES];
} proto_login_key;

_Static_assert(PROTO_TOKEN_BYTES == 32u, "login payload is 32 bytes");
_Static_assert(sizeof(struct proto_login_key) == 32, "login payload is 32 bytes");
_Static_assert(PROTO_LOGIN_KEY == 1, "login type is 1");
_Static_assert(PROTO_LOGIN_MAGIC != PROTO_FOURCC('C', 'T', 'L', '1'), "distinct from CTL1");
_Static_assert(PROTO_LOGIN_MAGIC != PROTO_FOURCC('V', 'E', 'W', '1'), "distinct from VEW1");

#endif
