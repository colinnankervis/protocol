/* Account and session token.
 *
 * The historian stores the username and the password and checks them.
 * Every other process sees only this token. Kinds are the DBA, the
 * human game master, the human player, and the agent. Agents
 * authenticate because they speak the view protocol. A token has an
 * expiry. There is no second credential scheme in this layout.
 */

#ifndef PROTOCOL_AUTH_H
#define PROTOCOL_AUTH_H

#include "common.h"

#define PROTO_AUTH_MAGIC PROTO_FOURCC('A', 'U', 'T', '1')

/* The token itself is proto_token in common.h. This record is the
 * account as other processes may see it. The password column stays in
 * historian/auth and is not a field here, so it cannot ride along on
 * the view socket or the handoff.
 */
typedef struct proto_account {
	uint32_t magic;
	uint16_t version;
	uint16_t kind; /* proto_account_kind */
	uint64_t account_id;
	uint64_t expires_unix;
	uint16_t username_len;
	uint16_t reserved0;
	uint32_t reserved1;
	uint8_t username[PROTO_USERNAME_MAX];
} proto_account;

#endif
