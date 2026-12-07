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
 * The snapshot header carries ruleset_id and sim_tick. HELLO
 * does not. A ruleset6 snapshot follows the header with
 * proto_view6_window and 81 proto_map6_cell records, then the
 * objects, then a name table, the affordance sets, and that
 * actor's cargo section. The actor is the player account, or
 * the earliest admitted unit on a caste socket.
 * Every applied ruleset6 action also produces a RESULT frame.
 * docs/architecture/ruleset.md.
 */

#ifndef PROTOCOL_VIEW_H
#define PROTOCOL_VIEW_H

#include "map/map.h"
#include "queue/queue.h"

#include <stddef.h>
#include <string.h>

#define PROTO_VIEW_MAGIC PROTO_FOURCC('V', 'E', 'W', '1')

#define PROTO_VIEW_MAX_CELLS 256u
#define PROTO_VIEW_MAX_OBJECTS 128u
#define PROTO_VIEW_MAX_ACTIONS 64u

/* Bodies one connection may hold. A player uses one. A caste uses
 * up to this many, and a spawn past it is refused. */
#define PROTO_ACTOR_CAP 16u

enum proto_view_type {
	PROTO_VIEW_HELLO = 1,
	PROTO_VIEW_SNAPSHOT = 2,
	PROTO_VIEW_ACTIONS = 3,
	PROTO_VIEW_HINT = 4,
	PROTO_VIEW_COMMAND = 5,
	PROTO_VIEW_REJECT = 6,
	PROTO_VIEW_HEARTBEAT = 7,
	PROTO_VIEW_RESULT = 8,
	PROTO_VIEW_SAY = 9,
	PROTO_VIEW_DELTA = 10,
	PROTO_VIEW_REQUEST_FULL = 11, /* nbytes 0; asks for a full snapshot */
	PROTO_VIEW_CAPABILITY = 12, /* nbytes is the s-expression; no proto_action */
	PROTO_VIEW_GM = 13, /* game master -> comm; proto_gm_admin */
	PROTO_VIEW_GM_REPLY = 14, /* comm -> that client; proto_gm_reply */
	PROTO_VIEW_CASTE = 15, /* worker -> comm after HELLO; proto_view_caste */
	PROTO_VIEW_ROSTER = 16, /* comm -> worker; proto_view_roster */
	PROTO_VIEW_TEXT = 17, /* comm -> that game master; proto_scan_text */
	PROTO_VIEW_BUNDLE = 18, /* comm -> peer; proto_view_bundle, then entries */
	PROTO_VIEW_COMMANDS = 19, /* worker -> comm; proto_view_commands, then entries */
	/* System channel. None of these records carries an actor_id.
	 * ACCOUNT follows HELLO when a belief map was opened or this
	 * login has a team name.
	 * MAP_REQUEST nbytes 0 asks for every live belief leaf.
	 * LEAF_GRID is the in-memory leaf flags. It is not a delta.
	 */
	PROTO_VIEW_ACCOUNT = 20,
	PROTO_VIEW_MAP_REQUEST = 21,
	PROTO_VIEW_MAP_IMAGE = 22,
	PROTO_VIEW_MAP_DELTA = 23,
	/* Spoken line. Not an action and never queued. The payload is
	 * proto_chat and then text_len bytes. Scope stays with the client.
	 */
	PROTO_VIEW_CHAT = 24,
	/* Desire, inspect, and inspect request. Not commands and not
	 * actions. The payload is a byte cursor, not a struct.
	 * docs/architecture/desire-inspect.md and
	 * docs/architecture/inspect-request.md.
	 */
	PROTO_VIEW_DESIRE = 25,
	PROTO_VIEW_INSPECT = 26,
	PROTO_VIEW_INSPECT_REQUEST = 27,
	/* In-memory belief leaves. The payload is proto_view_leaf_grid.
	 * No actor id. A flag-clear login does not send it.
	 */
	PROTO_VIEW_LEAF_GRID = 28
};

/* Presentation command. Not a proto_view_type, not an action id,
 * never queued, and never named in a ruleset predicate list.
 * The client opens its map view when this command is named.
 * It is not on the wire.
 */
#define PROTO_VIEW_MAP 0x100u

/* One cell readout. nbytes is the text length. Bytes past nbytes
 * are 0. seq is the applied command. The same struct is the
 * control-region annex. The frame payload is the whole struct.
 */
#define PROTO_SCAN_MAX 1024u

typedef struct proto_scan_text {
	uint64_t seq;
	uint32_t nbytes;
	uint32_t reserved;
	uint8_t bytes[PROTO_SCAN_MAX];
} proto_scan_text;

/* One registration. caste_id 0 is a memory load and is not a spawn
 * target. Any other value is caste.id in 1..INT32_MAX. reserved is 0.
 */
#define PROTO_ROSTER_BIRTH 1u
#define PROTO_ROSTER_DEATH 2u

typedef struct proto_view_caste {
	uint32_t caste_id;
	uint32_t reserved;
} proto_view_caste;

/* Birth or death of one unit on this socket. The caste id is the
 * socket, not a field here. op is PROTO_ROSTER_BIRTH or
 * PROTO_ROSTER_DEATH. reserved is 0.
 */
typedef struct proto_view_roster {
	uint32_t op;
	uint32_t reserved;
	uint64_t actor_id;
	uint64_t object_id;
} proto_view_roster;

_Static_assert(sizeof(struct proto_view_caste) == 8u, "caste register");
_Static_assert(sizeof(struct proto_view_roster) == 24u, "roster frame");
_Static_assert(offsetof(struct proto_view_roster, actor_id) == 8u, "roster actor");
_Static_assert(offsetof(struct proto_view_roster, object_id) == 16u, "roster object");

/* One capability-request s-expression. On a player socket, nbytes is
 * the s-expression length. On a caste socket the payload is
 * PROTO_CAPABILITY_ACTOR_HEADER bytes followed by that s-expression,
 * and nbytes counts both. 0 and a length above the max are a bad
 * length. Printable ASCII is 0x20..0x7E, plus tab, LF, and CR. The
 * s-expression lives in the control-region annex, not in a
 * proto_action. The header does not.
 */
#define PROTO_CAPABILITY_MAX 1024u

/* Caste capability prefix. magic is CAP1, reserved is 0, actor_id is
 * the admitted body. The bytes after this prefix are the s-expression
 * proto_capability_bytes_ok already checks. PROTO_CAPABILITY_MAX still
 * bounds that text, not the header.
 */
#define PROTO_CAPABILITY_ACTOR_MAGIC PROTO_FOURCC('C', 'A', 'P', '1')
#define PROTO_CAPABILITY_ACTOR_HEADER 16u

struct proto_capability_actor_header {
	uint32_t magic;
	uint32_t reserved;
	uint64_t actor_id;
};

_Static_assert(sizeof(struct proto_capability_actor_header) == PROTO_CAPABILITY_ACTOR_HEADER,
	       "CAP1 header");
_Static_assert(offsetof(struct proto_capability_actor_header, actor_id) == 8u,
	       "CAP1 actor");

/* One generation of per-actor views. count is 0..PROTO_ACTOR_CAP.
 * A player bundle has count 1. Each entry follows the header:
 * proto_view_bundle_entry, then nbytes of a snapshot or a delta.
 * A snapshot payload is the snapshot header, cells, objects, the
 * name table, that actor's affordances, that actor's cargo, then
 * the actions header and its ids. A delta payload is the delta
 * header plus that actor's ops. Roster frames are not inside this.
 */
typedef struct proto_view_bundle {
	uint64_t generation;
	uint32_t count;
	uint32_t reserved;
} proto_view_bundle;

typedef struct proto_view_bundle_entry {
	uint64_t actor_id;
	uint16_t kind; /* PROTO_VIEW_SNAPSHOT or PROTO_VIEW_DELTA */
	uint16_t reserved;
	uint32_t nbytes;
} proto_view_bundle_entry;

/* One think of capability requests. count is 1..PROTO_ACTOR_CAP.
 * Each entry is proto_view_command_entry, then nbytes of the
 * s-expression. The actor header names the body.
 */
typedef struct proto_view_commands {
	uint32_t count;
	uint32_t reserved;
} proto_view_commands;

typedef struct proto_view_command_entry {
	uint32_t nbytes;
	uint32_t reserved;
	struct proto_capability_actor_header header;
} proto_view_command_entry;

_Static_assert(sizeof(struct proto_view_bundle) == 16u, "view bundle");
_Static_assert(sizeof(struct proto_view_bundle_entry) == 16u, "bundle entry");
_Static_assert(sizeof(struct proto_view_commands) == 8u, "command bundle");
_Static_assert(sizeof(struct proto_view_command_entry) == 24u, "command entry");
_Static_assert(offsetof(struct proto_view_command_entry, header) == 8u,
	       "command actor");

/* One spoken line. text_len is 1..PROTO_SAY_MAX. name_len is
 * 1..PROTO_SAY_NAME_MAX. Bytes past each length are 0. The name
 * is the username the client shows in the top bar. The client
 * sends account_id 0. Comm writes the authenticated account and
 * the same record to every live connection. Text is printable
 * ASCII. A name byte is a letter or a digit. This is not an action.
 */
#define PROTO_SAY_MAX 80u
#define PROTO_SAY_NAME_MAX 20u

/* Spoken line on the client socket and on the message ring.
 * scope is team, world, or whisper. target is the whisper
 * account, otherwise 0. name is the sender display name.
 * target_name is the whisper display name, otherwise empty.
 * Counted name bytes are a letter, then letters, digits, or
 * '_'. Bytes past each length are 0. text_len bytes follow
 * this record and are not padded. text_len is 1..PROTO_CHAT_MAX.
 * Each text byte is printable ASCII. reserved0, reserved1, and
 * reserved2 are 0. The record is 96 bytes. This is not an action.
 */
#define PROTO_CHAT_TEAM 1u
#define PROTO_CHAT_WORLD 2u
#define PROTO_CHAT_WHISPER 3u
#define PROTO_CHAT_MAX PROTO_SAY_MAX

typedef struct proto_chat {
	uint64_t from_account;
	uint8_t scope;
	uint8_t name_len;
	uint8_t target_len;
	uint8_t reserved0[5];
	uint64_t target;
	uint16_t text_len;
	uint16_t reserved1;
	uint32_t reserved2;
	char name[PROTO_USERNAME_MAX];
	char target_name[PROTO_USERNAME_MAX];
} proto_chat;

/* Gameplay outcome of one applied action. REJECT stays the
 * admission failure (bad token, flood, full queue) that happens
 * before the slot is applied. A capability packet that fails
 * validation is also a REJECT, after the bytes are queued.
 * proto_map6_result.reserved1 is 1 on that row and 0 on a RESULT.
 * RESULT is what apply decided.
 * OK is success. REJECTED is a move into water, mountain, or
 * off the grid. Deposit returns REJECTED with detail 0 only
 * when the restore insert fails and the id is not back in the
 * player list. Off-grid movement keeps REJECTED detail 0.
 * action_id distinguishes them. Water and mountain still carry
 * the terrain id in detail. NO_TARGET means the target is
 * missing or is the wrong kind. EMPTY means there is nothing
 * to take. It is the harvest code for a deer at quantity 0.
 * Deposit of an id that is not in the pack is NOT_AFFORDED,
 * not EMPTY. FULL means an inventory or a store cannot take
 * more. NO_ACTOR means the account has no player.
 * OUT_OF_RANGE means the actor is more than one cell from the
 * target. Distance is Chebyshev: the actor's cell and the
 * eight neighbors are in range. Deposit does not return
 * OUT_OF_RANGE. NOT_AFFORDED means the (action, target) pair
 * is not in the published affordance set, a listed cell became
 * occupied, or a deposit whose hall count is not exactly one.
 * detail on harvest and deposit is 0, including the deposit
 * REJECTED case above.
 */
enum proto_result_code {
	PROTO_RESULT_OK = 0,
	PROTO_RESULT_REJECTED = 1,
	PROTO_RESULT_NO_TARGET = 2,
	PROTO_RESULT_EMPTY = 3,
	PROTO_RESULT_FULL = 4,
	PROTO_RESULT_NO_ACTOR = 5,
	PROTO_RESULT_OUT_OF_RANGE = 6,
	PROTO_RESULT_NOT_AFFORDED = 7,
	PROTO_RESULT_RELEASED = 8 /* actor id released; the body stays */
};

enum proto_view_flags {
	PROTO_VIEW_MORE = 1u << 0, /* another snapshot follows */
	PROTO_VIEW_PAUSED = 1u << 1, /* ruleset6 tick is paused */
	PROTO_VIEW_PAUSE_GM = 1u << 2 /* pause switch is gm */
};

enum proto_view_reject {
	PROTO_VIEW_REJECT_BAD_TOKEN = 1,
	PROTO_VIEW_REJECT_NOT_ALLOWED = 2,
	PROTO_VIEW_REJECT_FLOOD = 3,
	PROTO_VIEW_REJECT_BAD_FIELD = 4,
	PROTO_VIEW_REJECT_QUEUE_FULL = 5,
	PROTO_VIEW_REJECT_STALE = 6, /* world-version or agent-version behind */
	PROTO_VIEW_REJECT_EXPIRED = 7,
	PROTO_VIEW_REJECT_BAD_SCHEMA = 8,
	PROTO_VIEW_REJECT_UNKNOWN = 9, /* affordance-id is not registered */
	PROTO_VIEW_REJECT_BUSY = 10 /* that actor already has a command in the ring */
};

/* 1 when every byte is printable ASCII or tab, LF, or CR, and the
 * length is 1..PROTO_CAPABILITY_MAX. 0 otherwise. A failure is
 * refused before the s-expression is parsed.
 */
static inline int proto_capability_bytes_ok(const uint8_t *bytes, uint32_t n)
{
	uint32_t i;

	if (bytes == NULL || n == 0 || n > PROTO_CAPABILITY_MAX)
		return 0;
	for (i = 0; i < n; i++) {
		uint8_t c = bytes[i];

		if (c == '\t' || c == '\n' || c == '\r')
			continue;
		if (c < 0x20 || c > 0x7e)
			return 0;
	}
	return 1;
}

/* Comm sends this after it accepts the login key. The client does
 * not send it, and this record is not the first message on the
 * port. token.bytes are zero. The fill is docs/architecture/login.md.
 * The login frame is login/login.h.
 */
/* name_len is 0..PROTO_USERNAME_MAX. Bytes past name_len are 0.
 * name_reserved and name_tail are 0. The daemon is the only sender.
 */
typedef struct proto_view_hello {
	proto_token token;
	uint64_t game_id;
	uint16_t name_len;
	uint16_t name_reserved;
	uint8_t name[PROTO_USERNAME_MAX];
	uint32_t name_tail;
} proto_view_hello;

_Static_assert(sizeof(struct proto_token) == 56u, "token");
_Static_assert(offsetof(struct proto_view_hello, game_id) == 56u, "hello game");
_Static_assert(offsetof(struct proto_view_hello, name_len) == 64u, "hello name");
_Static_assert(offsetof(struct proto_view_hello, name) == 68u, "hello name bytes");
_Static_assert(sizeof(struct proto_view_hello) == 104u, "view hello");

/* The frame nbytes is this header. When ruleset_id is 6,
 * proto_view6_window and 81 proto_map6_cell records follow,
 * then object_count proto_map_object records. Counts stay
 * within the MAX_ constants. A name table follows the objects:
 * proto_view_names, then count proto_view_name prefixes. Each
 * prefix is followed by len name bytes and zero pad so the
 * record ends on a 4-byte boundary. After that table, ruleset6
 * appends affordance sets: proto_view_affords, then actor_count
 * actors. Each actor is proto_view_afford_actor, then
 * action_count actions. Each action is proto_view_afford_action,
 * then target_count proto_afford_target records. action_count
 * is the number of action records that follow that actor header.
 * The wire copy omits another actor's entire DEPOSIT action, and
 * omits TRACE_MODE and TRACE_TARGET the same way, so that actor's
 * action_count can be lower than the cache count. The owning
 * account still receives its own deposit targets. After those
 * sets, ruleset6 appends one cargo section: proto_view_cargo,
 * then count proto_view_cargo_item records. Each item is
 * followed by name_len bytes and zero pad to a 4-byte boundary.
 * Count 0 is the 16-byte header and no items. An id with no
 * linked presentation does not append that trailer.
 * A cell has a flags word (map version 2). An object's flags word
 * is the old reserved word. ruleset_id is the small id of the
 * ruleset that produced the observation. 0 names none. 6 is
 * ruleset6. sim_tick is the ruleset6 tick that published this
 * view. reserved is 0. PROTO_VIEW_MORE means the view
 * continues in the next snapshot, which carries the same
 * ruleset_id and the same sim_tick. PROTO_VIEW_PAUSED means
 * the ruleset6 tick is paused. PROTO_VIEW_PAUSE_GM means the
 * pause switch is gm. HELLO does not carry these ids.
 * world_version and agent_version are simulation counters.
 * They are not generation and they are not sim_tick.
 * agent_version is the addressed body's counter.
 */
#define PROTO_VIEW_NAME_MAX PROTO_MAP6_NAME_MAX

typedef struct proto_view_snapshot {
	uint64_t generation;
	uint32_t flags;
	uint32_t cell_count;
	uint32_t object_count;
	uint32_t ruleset_id;
	uint32_t reserved;
	uint64_t sim_tick;
	uint64_t world_version;
	uint64_t agent_version;
} proto_view_snapshot;

/* PROTO_VIEW_DELTA payload. nbytes on the frame is this header
 * plus every op. base_world_version is the version the ops apply
 * to. world_version and agent_version are the counters after the
 * ops. agent_version is the addressed body's counter. A full
 * snapshot remains the fallback. PROTO_VIEW_MORE on a delta is
 * not a continued view.
 * Each op is proto_delta_op, then nbytes body bytes.
 * CELL_REPLACE and CELL_ADD carry one proto_map_cell.
 * CELL_REMOVE carries int32 x, int32 y.
 * OBJECT_REPLACE and OBJECT_ADD carry proto_map_object, then
 * uint16 name_len, uint16 name_reserved, name_len bytes, and
 * zero pad to 4.
 * OBJECT_REMOVE carries uint64 object_id.
 * AFFORD_REPLACE and AFFORD_ADD carry uint64 actor_id, uint16
 * action_id, uint16 target_count, uint32 reserved, then
 * target_count proto_afford_target records.
 * AFFORD_REMOVE carries uint64 actor_id, uint16 action_id,
 * uint16 reserved0, uint32 reserved1.
 * CARGO_REPLACE and CARGO_ADD carry uint64 account_id, uint64
 * object_id, uint32 designation_id, int32 quantity, uint16
 * name_len, uint16 reserved, then name_len bytes and zero pad
 * to 4.
 * CARGO_REMOVE carries uint64 account_id, uint64 object_id.
 */
enum proto_delta_code {
	PROTO_DELTA_CELL_REPLACE = 1,
	PROTO_DELTA_CELL_ADD = 2,
	PROTO_DELTA_CELL_REMOVE = 3,
	PROTO_DELTA_OBJECT_REPLACE = 4,
	PROTO_DELTA_OBJECT_ADD = 5,
	PROTO_DELTA_OBJECT_REMOVE = 6,
	PROTO_DELTA_AFFORD_REPLACE = 7,
	PROTO_DELTA_AFFORD_ADD = 8,
	PROTO_DELTA_AFFORD_REMOVE = 9,
	PROTO_DELTA_CARGO_REPLACE = 10,
	PROTO_DELTA_CARGO_ADD = 11,
	PROTO_DELTA_CARGO_REMOVE = 12
};

typedef struct proto_view_delta {
	uint64_t generation;
	uint32_t flags;
	uint32_t op_count;
	uint32_t ruleset_id;
	uint32_t reserved;
	uint64_t sim_tick;
	uint64_t base_world_version;
	uint64_t world_version;
	uint64_t agent_version;
} proto_view_delta;

typedef struct proto_delta_op {
	uint16_t code; /* proto_delta_code */
	uint16_t reserved;
	uint32_t nbytes; /* body bytes after this header */
} proto_delta_op;

/* Present on a ruleset6 snapshot, after the object records. */
typedef struct proto_view_names {
	uint32_t count;
	uint32_t reserved;
} proto_view_names;

/* len bytes follow, then (4 - (len % 4)) % 4 zero bytes.
 * len is at most PROTO_VIEW_NAME_MAX.
 */
typedef struct proto_view_name {
	uint64_t object_id;
	uint16_t len;
	uint16_t reserved;
} proto_view_name;

/* Present on a ruleset6 snapshot, after the name table.
 * The live prefix of the cache affordance block. Not a frame.
 */
typedef struct proto_view_affords {
	uint32_t actor_count;
	uint32_t reserved;
} proto_view_affords;

typedef struct proto_view_afford_actor {
	uint64_t actor_id;
	uint16_t action_count;
	uint16_t reserved0;
	uint32_t reserved1;
} proto_view_afford_actor;

typedef struct proto_view_afford_action {
	uint16_t action_id;
	uint16_t target_count;
	uint32_t reserved;
} proto_view_afford_action;

/* Present on a ruleset6 snapshot, after the last affordance
 * target. account_id is the authenticated observer, including
 * when count is 0. cap is 8. name_len bytes follow each item,
 * then (4 - (name_len % 4)) % 4 zero bytes. name_len is at most
 * PROTO_VIEW_NAME_MAX. reserved0 and reserved1 are 0.
 * A container section follows this pack: proto_view_containers,
 * then count packs. Each pack is proto_view_cargo with
 * account_id equal to the container object id, then that
 * pack's items in this same item layout. count 0 is the
 * 8-byte header and no packs. Those packs are not the
 * observer's cargo.
 */
typedef struct proto_view_cargo {
	uint64_t account_id;
	uint32_t count;
	uint32_t cap;
} proto_view_cargo;

typedef struct proto_view_cargo_item {
	uint64_t object_id;
	uint32_t designation_id;
	int32_t quantity;
	uint16_t name_len;
	uint16_t reserved0;
	uint32_t reserved1;
} proto_view_cargo_item;

/* After the observer cargo. count is the number of container
 * packs that follow. reserved is 0.
 */
typedef struct proto_view_containers {
	uint32_t count;
	uint32_t reserved;
} proto_view_containers;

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
	uint16_t token_len; /* echoed command token_len, 0 if none */
	uint32_t action_id;
	uint8_t resume_token[PROTO_RESUME_TOKEN_MAX];
} proto_view_rejection;

/* Copy the command token onto an admission REJECT. token_len is
 * copied unchanged, including 0 and values above the cap. At most
 * PROTO_RESUME_TOKEN_MAX bytes are copied. A NULL command leaves
 * token_len 0.
 */
static inline void proto_view_reject_echo(struct proto_view_rejection *rej,
					   uint16_t reason, uint32_t action_id,
					   const struct proto_action *cmd)
{
	uint16_t n;

	memset(rej, 0, sizeof *rej);
	rej->reason = reason;
	rej->action_id = action_id;
	if (cmd == NULL)
		return;
	rej->token_len = cmd->token_len;
	n = cmd->token_len;
	if (n > PROTO_RESUME_TOKEN_MAX)
		n = (uint16_t)PROTO_RESUME_TOKEN_MAX;
	if (n != 0)
		memcpy(rej->resume_token, cmd->resume_token, n);
}

/* PROTO_VIEW_RESULT payload. One applied action. The same fields
 * as proto_map6_result, so a cache record can be copied onto the
 * wire. detail is optional and is 0 when it carries nothing.
 * token_len and resume_token are the command token, copied
 * unchanged. Bytes past token_len are 0. world_version and
 * agent_version are the counters after this action.
 * agent_version is the acting agent's counter.
 */
typedef struct proto_view_result {
	uint64_t seq;
	uint64_t actor_id;
	uint64_t target_id;
	uint16_t action_id;
	uint16_t result_code; /* proto_result_code */
	uint32_t detail;
	uint16_t token_len;
	uint16_t reserved;
	uint32_t reserved1;
	uint8_t resume_token[PROTO_RESUME_TOKEN_MAX];
	uint64_t world_version;
	uint64_t agent_version;
} proto_view_result;

/* Ruleset 6 window. It follows the snapshot or delta header and
 * is absent on every other ruleset. origin is the world coordinate
 * of local (0,0). The actor sits at local (4,4). A carried player
 * or agent sits at the positioned holder's cell; a holder with no
 * cell walks outward until one has a cell. publisher is 0
 * for a player and the actor id for an agent body. A snapshot then
 * carries cell_count proto_map6_cell records (the 9 by 9, world
 * coordinates, terrain_id 0 and watermark 0 outside the map).
 * A delta's cell replace and add bodies are proto_map6_cell.
 * Objects, the name table, affordances, cargo, and actions follow
 * a ruleset6 snapshot. The trailer symbols are proto_map6_*.
 */
#define PROTO_VIEW6_SIDE 9u
#define PROTO_VIEW6_CELLS (PROTO_VIEW6_SIDE * PROTO_VIEW6_SIDE)
#define PROTO_VIEW6_CENTER 4

typedef struct proto_view6_window {
	int32_t origin_x;
	int32_t origin_y;
	uint32_t reserved0;
	uint32_t reserved1;
	uint64_t publisher;
	uint64_t world_gen;
} proto_view6_window;

_Static_assert(sizeof(struct proto_view_snapshot) == 56u, "snapshot");
_Static_assert(sizeof(struct proto_view_delta) == 56u, "delta");
_Static_assert(sizeof(struct proto_view6_window) == 32u, "view6 window");
_Static_assert(PROTO_VIEW6_CELLS == 81u, "view6 cells");
_Static_assert(offsetof(struct proto_view6_window, publisher) == 16u, "view6 publisher");
_Static_assert(offsetof(struct proto_view6_window, world_gen) == 24u, "view6 world");
_Static_assert(offsetof(struct proto_view_delta, base_world_version) == 32u, "delta base");
_Static_assert(offsetof(struct proto_view_delta, world_version) == 40u, "delta world");
_Static_assert(offsetof(struct proto_view_delta, agent_version) == 48u, "delta agent");
_Static_assert(sizeof(struct proto_delta_op) == 8u, "delta op");
_Static_assert(offsetof(struct proto_view_snapshot, flags) == 8u, "snap flags");
_Static_assert(offsetof(struct proto_view_snapshot, ruleset_id) == 20u, "snap ruleset");
_Static_assert(offsetof(struct proto_view_snapshot, reserved) == 24u, "snap reserved");
_Static_assert(offsetof(struct proto_view_snapshot, world_version) == 40u, "snap world");
_Static_assert(offsetof(struct proto_view_snapshot, agent_version) == 48u, "snap agent");
_Static_assert(sizeof(struct proto_view_affords) == 8u, "afford header");
_Static_assert(sizeof(struct proto_view_afford_actor) == 16u, "afford actor");
_Static_assert(sizeof(struct proto_view_afford_action) == 8u, "afford action");
_Static_assert(sizeof(struct proto_view_cargo) == 16u, "view cargo");
_Static_assert(offsetof(struct proto_view_cargo, count) == 8u, "view cargo count");
_Static_assert(sizeof(struct proto_view_cargo_item) == 24u, "view cargo item");
_Static_assert(sizeof(struct proto_view_containers) == 8u, "view containers");
_Static_assert(offsetof(struct proto_view_cargo_item, name_len) == 16u, "view cargo name");
_Static_assert(offsetof(struct proto_view_cargo_item, reserved1) == 20u, "view cargo pad");
_Static_assert(offsetof(struct proto_view_snapshot, sim_tick) == 32u, "sim_tick");
/* PROTO_VIEW_SAY payload. account_id, text_len, name_len, 80 text
 * bytes, and 20 name bytes. sizeof is 112. Communication does not
 * accept this frame. A spoken line is PROTO_VIEW_CHAT.
 */
typedef struct proto_view_say {
	uint64_t account_id;
	uint16_t text_len;
	uint16_t name_len;
	uint8_t text[PROTO_SAY_MAX];
	uint8_t name[PROTO_SAY_NAME_MAX];
} proto_view_say;

_Static_assert(sizeof(struct proto_view_rejection) == 72u, "view rejection");
_Static_assert(offsetof(struct proto_view_rejection, resume_token) == 8u,
	       "reject token");
_Static_assert(sizeof(struct proto_view_result) == 120u, "view result");
_Static_assert(offsetof(struct proto_view_result, token_len) == 32u, "result token");
_Static_assert(offsetof(struct proto_view_result, resume_token) == 40u,
	       "result token bytes");
_Static_assert(offsetof(struct proto_view_result, world_version) == 104u,
	       "result world");
_Static_assert(offsetof(struct proto_view_result, agent_version) == 112u,
	       "result agent");
_Static_assert(sizeof(struct proto_view_result) == sizeof(struct proto_map6_result),
	       "result matches cache");
_Static_assert(sizeof(struct proto_view_say) == 112u, "say record");
_Static_assert(offsetof(struct proto_view_say, text) == 12u, "say text");
_Static_assert(offsetof(struct proto_view_say, name) == 92u, "say name");
_Static_assert(sizeof(struct proto_chat) == 96u, "chat record");
_Static_assert(offsetof(struct proto_chat, scope) == 8u, "chat scope");
_Static_assert(offsetof(struct proto_chat, target) == 16u, "chat target");
_Static_assert(offsetof(struct proto_chat, text_len) == 24u, "chat text");
_Static_assert(offsetof(struct proto_chat, name) == 32u, "chat name");
_Static_assert(offsetof(struct proto_chat, target_name) == 64u, "chat target name");
_Static_assert(offsetof(struct proto_view_result, result_code) ==
		       offsetof(struct proto_map6_result, result_code),
	       "result code offset");

/* Game-master slots / load / unload. Comm forwards the record to
 * agenthost and returns proto_gm_reply on the same client socket.
 * The host places the worker and the slot. Lengths are the
 * authority. Bytes past each length are 0. Names are a letter,
 * then letters, digits, '_', or '-'. This is not an action and
 * it is not queued for sim.
 * kind is 0. Kind 2 or 3 is refused and gets no reply.
 * reserved1 is the load rate, an integer count of tenths from
 * 1 to 100. 1 is once every 10 seconds. 100 is ten times a
 * second. Slots, unload, and drop keep reserved1 at 0.
 * Unload and drop name the key and the caste type, ordinal >= 1.
 * Load names the rate, the key, and the script. Ordinal 0 lets
 * the host insert or reattach. Ordinal >= 1 reattaches that
 * display of the script. Load-new always inserts and keeps
 * ordinal 0. Drop deletes the caste row.
 */
enum proto_gm_op {
	PROTO_GM_SLOTS = 1,
	PROTO_GM_UNLOAD = 2,
	PROTO_GM_LOAD = 3,
	PROTO_GM_DROP = 4,
	PROTO_GM_LOAD_NEW = 5
};

#define PROTO_GM_RATE_MIN 1u
#define PROTO_GM_RATE_MAX 100u

typedef struct proto_gm_admin {
	uint16_t op;
	uint8_t kind;
	uint8_t reserved1;
	uint8_t worker_len;
	uint8_t key_len;
	uint8_t script_len;
	uint8_t reserved0;
	uint32_t ordinal;
	uint8_t worker[32];
	uint8_t key[32];
	uint8_t script[32];
} proto_gm_admin;

#define PROTO_GM_TEXT_MAX 512u

typedef struct proto_gm_reply {
	uint16_t op;
	uint16_t status;
	uint16_t text_len;
	uint16_t reserved;
	uint8_t text[PROTO_GM_TEXT_MAX];
} proto_gm_reply;

_Static_assert(sizeof(struct proto_gm_admin) == 108u, "gm admin");
_Static_assert(offsetof(struct proto_gm_admin, ordinal) == 8u, "gm ordinal");
_Static_assert(offsetof(struct proto_gm_admin, worker) == 12u, "gm worker");
_Static_assert(offsetof(struct proto_gm_admin, key) == 44u, "gm key");
_Static_assert(offsetof(struct proto_gm_admin, script) == 76u, "gm script");
_Static_assert(sizeof(struct proto_gm_reply) == 520u, "gm reply");
_Static_assert(offsetof(struct proto_gm_reply, text) == 8u, "gm text");

#define PROTO_TEAM_NAME_MAX 64u

/* Sent after HELLO when a belief map was opened, or when this login
 * has a team name. belief_map is 1 only when a cache was opened.
 * team_len 0 is this 8-byte frame. A team name is team_len bytes
 * after this struct, 1 through PROTO_TEAM_NAME_MAX, and nbytes is
 * 8 plus team_len. Those bytes are printable ASCII. reserved1 and
 * reserved2 are 0. belief_map 0 with team_len 0 is not a frame.
 * A clear flag with no team omits the frame. This record has no
 * actor_id.
 */
typedef struct proto_view_account {
	uint8_t belief_map;
	uint8_t team_len;
	uint16_t reserved1;
	uint32_t reserved2;
} proto_view_account;

/* MAP_REQUEST payload when nbytes is the size of this struct.
 * nbytes 0 is the same as reserved 0: every live belief leaf.
 * watermark is the highest watermark the receiver has applied.
 * have_base is 0 or 1. There is no actor_id.
 * reserved 0 names every live leaf. reserved 0xffffffff names
 * the leaf under this session's body. reserved in 1..leaf_count
 * names leaf reserved-1, so leaf 0 is 1 and leaf 6 is 7.
 * Any other reserved is rejected. A world_gen mismatch,
 * have_base 0, or a missing image is answered with MAP_IMAGE
 * chunks, not a delta. A leaf answer also carries LEAF_GRID.
 */
typedef struct proto_view_map_request {
	uint64_t world_gen;
	uint64_t watermark;
	uint32_t have_base;
	uint32_t reserved;
} proto_view_map_request;

/* All bits set: the leaf under the body, resolved by the daemon. */
#define PROTO_VIEW_LEAF_BODY 0xffffffffu

/* One flag per scaffold leaf. Index is ly * leaves_wide + lx.
 * live[i] is 1 when that belief leaf exists in memory, including
 * a leaf whose cells are all terrain 0. The array is the whole
 * grid, not a delta. reserved is 0. This record has no actor_id.
 */
typedef struct proto_view_leaf_grid {
	uint16_t leaves_wide;
	uint16_t side;
	uint16_t leaf_count;
	uint16_t reserved;
	uint64_t world_gen;
	uint8_t live[PROTO_SCAFFOLD_LEAVES];
} proto_view_leaf_grid;

/* MAP_DELTA header. The payload is this struct, then
 * proto_view6_window, then op_count proto_delta_op records.
 * A cell replace body is proto_map6_cell. world_gen is the
 * image the ops belong to. base_watermark is the receiver's
 * highest applied watermark; ops are strictly newer.
 * PROTO_VIEW_MORE is clear on the single frame this header
 * is used for. An op list that would pass PROTO_DELTA_MAX
 * is sent as MAP_IMAGE chunks instead. This is not a
 * resized proto_view_delta.
 */
typedef struct proto_view_map_delta {
	uint64_t world_gen;
	uint64_t base_watermark;
	uint64_t generation;
	uint32_t flags;
	uint32_t op_count;
	uint32_t ruleset_id;
	uint32_t reserved;
	uint64_t sim_tick;
} proto_view_map_delta;

_Static_assert(sizeof(struct proto_view_account) == 8u, "account frame");

/* 1 when every byte is printable ASCII and len is in range. */
static inline int proto_team_name_ok(const uint8_t *bytes, uint8_t len)
{
	uint8_t i;

	if (bytes == NULL || len == 0 || len > PROTO_TEAM_NAME_MAX)
		return 0;
	for (i = 0; i < len; i++) {
		if (bytes[i] < 0x20 || bytes[i] > 0x7e)
			return 0;
	}
	return 1;
}
_Static_assert(sizeof(struct proto_view_map_request) == 24u, "map request");
_Static_assert(sizeof(struct proto_view_leaf_grid) == 32u, "leaf grid");
_Static_assert(offsetof(struct proto_view_leaf_grid, world_gen) == 8u, "leaf grid world");
_Static_assert(offsetof(struct proto_view_leaf_grid, live) == 16u, "leaf grid flags");
_Static_assert(PROTO_SCAFFOLD_LEAVES == 16u, "leaf grid width");
_Static_assert(offsetof(struct proto_view_map_request, watermark) == 8u,
	       "map request watermark");
_Static_assert(sizeof(struct proto_view_map_delta) == 48u, "map delta");
_Static_assert(offsetof(struct proto_view_map_delta, world_gen) == 0u, "map delta world");
_Static_assert(offsetof(struct proto_view_map_delta, base_watermark) == 8u,
	       "map delta watermark");
_Static_assert(PROTO_VIEW_MAP > (unsigned)PROTO_VIEW_MAP_DELTA, "map command");
_Static_assert(PROTO_VIEW_MAP != PROTO_ACTION_SCAN, "map command is not scan");

static inline int proto_gm_name_ok(const uint8_t *bytes, uint8_t len, size_t cap)
{
	uint8_t i;

	if (bytes == NULL || len == 0 || (size_t)len > 31u || (size_t)len >= cap)
		return 0;
	if (!((bytes[0] >= 'A' && bytes[0] <= 'Z') ||
	      (bytes[0] >= 'a' && bytes[0] <= 'z')))
		return 0;
	for (i = 1; i < len; i++) {
		uint8_t c = bytes[i];

		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
		    (c >= '0' && c <= '9') || c == '_' || c == '-')
			continue;
		return 0;
	}
	for (i = len; (size_t)i < cap; i++) {
		if (bytes[i] != 0)
			return 0;
	}
	return 1;
}

static inline int proto_gm_zeros(const uint8_t *bytes, size_t cap)
{
	size_t i;

	if (bytes == NULL)
		return 0;
	for (i = 0; i < cap; i++) {
		if (bytes[i] != 0)
			return 0;
	}
	return 1;
}

/* 1 when the record is a slots, unload, drop, or load command. */
static inline int proto_gm_rate_ok(uint8_t rate)
{
	return rate >= PROTO_GM_RATE_MIN && rate <= PROTO_GM_RATE_MAX;
}

static inline int proto_gm_admin_ok(const struct proto_gm_admin *row)
{
	int worker_empty;
	int key_empty;
	int script_empty;

	if (row == NULL || row->reserved0 != 0)
		return 0;
	worker_empty = row->worker_len == 0 &&
		       proto_gm_zeros(row->worker, sizeof row->worker);
	key_empty = row->key_len == 0 &&
		    proto_gm_zeros(row->key, sizeof row->key);
	script_empty = row->script_len == 0 &&
		       proto_gm_zeros(row->script, sizeof row->script);
	if (row->op == (uint16_t)PROTO_GM_SLOTS)
		return row->kind == 0 && row->reserved1 == 0 &&
		       row->ordinal == 0 && key_empty && script_empty &&
		       proto_gm_name_ok(row->worker, row->worker_len,
					sizeof row->worker);
	if ((row->op == (uint16_t)PROTO_GM_UNLOAD ||
	     row->op == (uint16_t)PROTO_GM_DROP) &&
	    row->kind == 0)
		return row->reserved1 == 0 && row->ordinal >= 1u &&
		       worker_empty &&
		       proto_gm_name_ok(row->key, row->key_len, sizeof row->key) &&
		       proto_gm_name_ok(row->script, row->script_len,
					sizeof row->script);
	if (row->op == (uint16_t)PROTO_GM_LOAD && row->kind == 0)
		return proto_gm_rate_ok(row->reserved1) && worker_empty &&
		       proto_gm_name_ok(row->key, row->key_len, sizeof row->key) &&
		       proto_gm_name_ok(row->script, row->script_len,
					sizeof row->script);
	if (row->op == (uint16_t)PROTO_GM_LOAD_NEW && row->kind == 0)
		return proto_gm_rate_ok(row->reserved1) && row->ordinal == 0 &&
		       worker_empty &&
		       proto_gm_name_ok(row->key, row->key_len, sizeof row->key) &&
		       proto_gm_name_ok(row->script, row->script_len,
					sizeof row->script);
	return 0;
}

/* Desire and inspect readers. These structs are not on the wire.
 * A wire struct would pad after the uint8. The cursor is little-endian,
 * the same as the other headers. Length checks only: any byte in the
 * token, goal, symbols, and body is accepted. A length that runs past
 * the record, a trailing byte, a compulsion outside 0..2, or a kind
 * outside 0..3 fails. Goal length and symbol length have no extra
 * minimum. to_actor_id 0 and to_account 0 still pass; message drops them.
 *
 * Desire: from_account u64, to_actor_id u64, compulsion u8,
 * token u16 length + bytes (1..64), goal u16 length + bytes,
 * constraints u16 count, then that many u16 length + bytes.
 *
 * Inspect: from_actor_id u64, to_account u64, kind u8,
 * token u16 length + bytes (0..64), body u16 length + bytes.
 *
 * Inspect request: from_account u64, actor_id u64, kind u8,
 * token u16 length + bytes (1..64). from_account 0 and actor_id 0
 * still pass; message drops them.
 */
#define PROTO_DESIRE_TOKEN_MAX 64u
#define PROTO_INSPECT_TOKEN_MAX 64u

struct proto_desire_view {
	uint64_t from_account;
	uint64_t to_actor_id;
	uint8_t compulsion;
	const uint8_t *token;
	uint16_t token_len;
	const uint8_t *goal;
	uint16_t goal_len;
	uint16_t constraint_n;
	const uint8_t *symbols;
	const uint8_t *end;
};

struct proto_inspect_view {
	uint64_t from_actor_id;
	uint64_t to_account;
	uint8_t kind;
	const uint8_t *token;
	uint16_t token_len;
	const uint8_t *body;
	uint16_t body_len;
};

static inline int proto_cursor_u16(const uint8_t **p, const uint8_t *end, uint16_t *out)
{
	if (p == NULL || *p == NULL || end == NULL || out == NULL || *p > end ||
	    (size_t)(end - *p) < 2u)
		return 0;
	memcpy(out, *p, 2u);
	*p += 2;
	return 1;
}

static inline int proto_cursor_span(const uint8_t **p, const uint8_t *end, uint16_t n,
				    const uint8_t **bytes)
{
	if (p == NULL || *p == NULL || end == NULL || bytes == NULL || *p > end ||
	    (size_t)(end - *p) < (size_t)n)
		return 0;
	*bytes = *p;
	*p += n;
	return 1;
}

/* 1 and *out filled when nbytes is exactly one desire. 0 otherwise.
 * Spans point into payload.
 */
static inline int proto_desire_open(const void *payload, uint32_t nbytes,
				    struct proto_desire_view *out)
{
	const uint8_t *p;
	const uint8_t *end;
	const uint8_t *token;
	const uint8_t *goal;
	const uint8_t *symbols;
	uint16_t token_len;
	uint16_t goal_len;
	uint16_t count;
	uint16_t i;
	uint64_t from_account;
	uint64_t to_actor_id;
	uint8_t compulsion;

	if (payload == NULL || out == NULL || nbytes < 24u)
		return 0;
	p = (const uint8_t *)payload;
	end = p + nbytes;
	memcpy(&from_account, p, 8u);
	memcpy(&to_actor_id, p + 8, 8u);
	compulsion = p[16];
	if (compulsion > 2u)
		return 0;
	p += 17;
	if (!proto_cursor_u16(&p, end, &token_len) || token_len < 1u ||
	    token_len > PROTO_DESIRE_TOKEN_MAX)
		return 0;
	if (!proto_cursor_span(&p, end, token_len, &token))
		return 0;
	if (!proto_cursor_u16(&p, end, &goal_len))
		return 0;
	if (!proto_cursor_span(&p, end, goal_len, &goal))
		return 0;
	if (!proto_cursor_u16(&p, end, &count))
		return 0;
	symbols = p;
	for (i = 0; i < count; i++) {
		uint16_t sym_len;
		const uint8_t *sym;

		if (!proto_cursor_u16(&p, end, &sym_len))
			return 0;
		if (!proto_cursor_span(&p, end, sym_len, &sym))
			return 0;
	}
	if (p != end)
		return 0;
	memset(out, 0, sizeof *out);
	out->from_account = from_account;
	out->to_actor_id = to_actor_id;
	out->compulsion = compulsion;
	out->token = token;
	out->token_len = token_len;
	out->goal = goal;
	out->goal_len = goal_len;
	out->constraint_n = count;
	out->symbols = symbols;
	out->end = end;
	return 1;
}

static inline int proto_desire_ok(const void *payload, uint32_t nbytes)
{
	struct proto_desire_view view;

	return proto_desire_open(payload, nbytes, &view);
}

/* 1 and the span filled for constraint index. 0 when index is past
 * the count or the view is unusable. A symbol length may be 0.
 */
static inline int proto_desire_symbol(const struct proto_desire_view *view, uint16_t index,
				      const uint8_t **bytes, uint16_t *len)
{
	const uint8_t *p;
	uint16_t i;

	if (view == NULL || bytes == NULL || len == NULL || view->symbols == NULL ||
	    view->end == NULL || index >= view->constraint_n)
		return 0;
	p = view->symbols;
	for (i = 0; i <= index; i++) {
		uint16_t n;
		const uint8_t *span;

		if (!proto_cursor_u16(&p, view->end, &n))
			return 0;
		if (!proto_cursor_span(&p, view->end, n, &span))
			return 0;
		if (i == index) {
			*bytes = span;
			*len = n;
			return 1;
		}
	}
	return 0;
}

/* 1 and *out filled when nbytes is exactly one inspect. 0 otherwise. */
static inline int proto_inspect_open(const void *payload, uint32_t nbytes,
				     struct proto_inspect_view *out)
{
	const uint8_t *p;
	const uint8_t *end;
	const uint8_t *token;
	const uint8_t *body;
	uint16_t token_len;
	uint16_t body_len;
	uint64_t from_actor_id;
	uint64_t to_account;
	uint8_t kind;

	if (payload == NULL || out == NULL || nbytes < 21u)
		return 0;
	p = (const uint8_t *)payload;
	end = p + nbytes;
	memcpy(&from_actor_id, p, 8u);
	memcpy(&to_account, p + 8, 8u);
	kind = p[16];
	if (kind > 3u)
		return 0;
	p += 17;
	if (!proto_cursor_u16(&p, end, &token_len) || token_len > PROTO_INSPECT_TOKEN_MAX)
		return 0;
	if (!proto_cursor_span(&p, end, token_len, &token))
		return 0;
	if (!proto_cursor_u16(&p, end, &body_len))
		return 0;
	if (!proto_cursor_span(&p, end, body_len, &body))
		return 0;
	if (p != end)
		return 0;
	memset(out, 0, sizeof *out);
	out->from_actor_id = from_actor_id;
	out->to_account = to_account;
	out->kind = kind;
	out->token = token;
	out->token_len = token_len;
	out->body = body;
	out->body_len = body_len;
	return 1;
}

static inline int proto_inspect_ok(const void *payload, uint32_t nbytes)
{
	struct proto_inspect_view view;

	return proto_inspect_open(payload, nbytes, &view);
}

/* 1 and the two ids filled when the first 16 bytes are present.
 * Kind and the token are not read.
 */
static inline int proto_inspect_request_ids(const void *payload, uint32_t nbytes,
					    uint64_t *from_account, uint64_t *actor_id)
{
	const uint8_t *p;

	if (payload == NULL || from_account == NULL || actor_id == NULL || nbytes < 16u)
		return 0;
	p = (const uint8_t *)payload;
	memcpy(from_account, p, 8u);
	memcpy(actor_id, p + 8, 8u);
	return 1;
}

/* 1 when nbytes is exactly one inspect request. 0 otherwise.
 * from_account 0 and actor_id 0 still pass.
 */
static inline int proto_inspect_request_ok(const void *payload, uint32_t nbytes)
{
	const uint8_t *p;
	const uint8_t *end;
	const uint8_t *token;
	uint16_t token_len;
	uint64_t from_account;
	uint64_t actor_id;
	uint8_t kind;

	if (!proto_inspect_request_ids(payload, nbytes, &from_account, &actor_id) ||
	    nbytes < 20u)
		return 0;
	(void)from_account;
	(void)actor_id;
	p = (const uint8_t *)payload;
	end = p + nbytes;
	kind = p[16];
	if (kind > 3u)
		return 0;
	p += 17;
	if (!proto_cursor_u16(&p, end, &token_len) || token_len < 1u ||
	    token_len > PROTO_INSPECT_TOKEN_MAX)
		return 0;
	if (!proto_cursor_span(&p, end, token_len, &token))
		return 0;
	return p == end;
}

#endif
