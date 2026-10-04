/* One write-once log record.
 *
 * Sim, comm, and the other processes insert this row into the
 * historian database. SQLite is the single-host store. MySQL is the
 * store for any other install. The insert does not pass through PHP.
 * Readers in historian/log derive a score or a leaderboard from rows
 * that are already there. A row is not updated.
 *
 * text is bounded. A longer diagnostic stays on the host that produced
 * it. The row carries the code and a short line.
 */

#ifndef PROTOCOL_LOG_H
#define PROTOCOL_LOG_H

#include "common.h"

#define PROTO_LOG_MAGIC PROTO_FOURCC('L', 'O', 'G', '1')
#define PROTO_LOG_TEXT_MAX 240u

enum proto_log_kind {
	PROTO_LOG_DEBUG = 1,
	PROTO_LOG_ACTION = 2,
	PROTO_LOG_NETWORK = 3,
	PROTO_LOG_METRIC = 4
};

typedef struct proto_log_record {
	uint32_t magic;
	uint16_t version;
	uint16_t kind; /* proto_log_kind */
	uint64_t time_unix_ns;
	uint64_t game_id;
	uint64_t actor_id;
	uint32_t shard_id;
	uint32_t code;
	uint16_t source; /* proto_log_source */
	uint16_t text_len;
	uint32_t reserved;
	uint8_t text[PROTO_LOG_TEXT_MAX];
} proto_log_record;

#endif
