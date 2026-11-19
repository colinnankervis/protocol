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
	PROTO_CONTROL_DELETE = 5,
	PROTO_CONTROL_CREATE_AGENT = 6,
	PROTO_CONTROL_DELETE_AGENT = 7,
	/* 8 and 9 were create-family and delete-family. They stay unused
	 * so start, stop, and restart keep 10, 11, and 12. */
	PROTO_CONTROL_START_AGENT = 10,
	PROTO_CONTROL_STOP_AGENT = 11,
	PROTO_CONTROL_RESTART_AGENT = 12,
	/* Tells the message process to re-read team and team_member.
	 * It does not stop the game. */
	PROTO_CONTROL_RELOAD_TEAMS = 13,
	/* Not a catalog opcode string. The accept thread reads one
	 * game config file and replies on this socket. It does not
	 * enqueue the request and does not set opcode. */
	PROTO_CONTROL_READ_CONFIG = 14
};

/* Reply type on the same socket. These are not request opcodes.
 * 0 is followed by the file bytes. 1 is an empty body: the file
 * is missing, too large, or not this host's game. 2 is an empty
 * body: the actor is not an application admin. */
#define PROTO_CONTROL_CONF_OK 0u
#define PROTO_CONTROL_CONF_UNAVAILABLE 1u
#define PROTO_CONTROL_CONF_REFUSED 2u
#define PROTO_CONTROL_CONF_MAX 65536u

/* catalog_id is the core.catalog row PHP just wrote.
 * CREATE carries the four names. Start, stop, restart, and delete
 * send those lengths as 0 and the master reads the names from that
 * row. Create-agent, delete-agent, start-agent, stop-agent, and
 * restart-agent put the supervising master's host id in host_id.
 * Create-agent and delete-agent put the agent name in config_name
 * and send the other name lengths as 0. Start-agent, stop-agent,
 * and restart-agent send the name lengths as 0. Wire values 8 and 9
 * are refused. reload-teams is 13. It asks the message process to
 * re-read team tables and does not stop the game.
 * read-config is 14. It is not a catalog opcode string. Name
 * lengths are 0. The master replies on this socket with the file
 * bytes and does not set opcode.
 * key is the shared secret, compared in full. It is not a
 * proto_token and it has no account id.
 * actor_user_id is the core.users id of the person who asked.
 * Every opcode carries it. Zero is refused.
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
	uint64_t actor_user_id;
} proto_control;

#endif
