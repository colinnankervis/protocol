/* Master control listener. Socket messages, each one a proto_frame
 * with PROTO_CONTROL_MAGIC followed by one proto_control payload.
 *
 * PHP sends these to the master. The catalog opcode strings are the
 * names of proto_control_opcode. The wire carries the enum, not the
 * letters. A login hint is a raw game key on the communication port.
 * It does not open with this magic, so it cannot parse as one of
 * these opcodes. That frame is login/login.h.
 *
 * Lengths are the authority for the name fields. Unused name bytes
 * and an unused key are zero. Names are at most 32 bytes and are not
 * required to be NUL-terminated.
 */

#ifndef PROTOCOL_CONTROL_H
#define PROTOCOL_CONTROL_H

#include "common.h"

#define PROTO_CONTROL_MAGIC PROTO_FOURCC('C', 'T', 'L', '1')
#define PROTO_CONTROL_NAME_MAX 32u

enum proto_control_opcode {
	PROTO_CONTROL_CREATE = 1,
	PROTO_CONTROL_START = 2,
	PROTO_CONTROL_STOP = 3,
	PROTO_CONTROL_RESTART = 4,
	PROTO_CONTROL_DELETE = 5
};

/* catalog_id is the core.catalog row PHP just wrote.
 * CREATE carries the four names. The other opcodes send those
 * lengths as 0 and the master reads the names from that row.
 * key is the shared secret, compared in full. It is not a
 * proto_token and it has no account id.
 */
typedef struct proto_control {
	uint64_t catalog_id;
	uint16_t game_name_len;
	uint16_t database_name_len;
	uint16_t config_name_len;
	uint16_t host_id_len;
	uint8_t game_name[PROTO_CONTROL_NAME_MAX];
	uint8_t database_name[PROTO_CONTROL_NAME_MAX];
	uint8_t config_name[PROTO_CONTROL_NAME_MAX];
	uint8_t host_id[PROTO_CONTROL_NAME_MAX];
	uint8_t key[PROTO_TOKEN_BYTES];
} proto_control;

#endif
