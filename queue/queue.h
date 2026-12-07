/* Per-session action queue in the control memfd.
 *
 * The comm thread for that session is the only writer. Sim is the only
 * reader. This is comm's only data write into that region. Comm
 * validates the command before it takes a slot. A full queue increments
 * dropped and the command is refused. Sim pulls a slot and performs it.
 * In the control memfd each queue is proto_control_region.session[i].queue
 * in region/region.h. One session has one writer.
 * docs/architecture/control-region.md.
 *
 * W, A, S, and D are the ids ruleset6 advertises when the
 * published affordance set has a destination: up, left, down,
 * and right. HARVEST and DEPOSIT are the ids ruleset6 adds
 * when the published set names that entity. Range is Chebyshev
 * distance at most 1. A harvest or deposit that is absent from
 * the set fails with PROTO_RESULT_NOT_AFFORDED.
 * ENTER and LEAVE are written by the communication daemon when
 * a player joins or leaves. They are not ACTIONS ids. actor_id
 * on those slots is the authenticated account. ENTER places an
 * object whose id is PROTO_PLAYER_OBJECT_BASE plus that account.
 * LEAVE keeps that entity, its cell, its inventory, and its
 * account. Flush only decides whether the leaf is written.
 * The value objects is not accepted.
 *
 * ruleset6 publishes a move only when the destination cell
 * exists, is not terrain_id PROTO_TERRAIN_WATER (1) or
 * PROTO_TERRAIN_MOUNTAIN (5), and is not occupied by another
 * entity that has a position. Coast, plains, and forest are
 * walkable when empty. A move that is not in that published
 * set fails with PROTO_RESULT_NOT_AFFORDED and does not change
 * the position. The position also stays when a listed cell
 * fails those checks after publish.
 *
 * KICK, DESTROY, CREATE, and MODIFY_TERRAIN are game-master
 * actions. The login kind arrives on the ENTER annex
 * proto_enter.reserved0 and stays on the player until LEAVE.
 * It is not an OBJ6 component. A client command carries
 * token_len 1..PROTO_RESUME_TOKEN_MAX and that many bytes in
 * resume_token. Bytes past token_len are 0. token_len 0 is
 * illegal on a PROTO_VIEW_COMMAND. ENTER and LEAVE are queued
 * by the communication daemon and keep token_len 0.
 * KICK names a player cell and does not change the world. The
 * result target_id is that account so communication can close
 * the socket, which posts LEAVE. DESTROY names the one body on
 * the cell. A player destroy also names the account in the
 * result and removes the carried entities. A hall destroy
 * removes the hall inventory. CREATE's target_id is designation
 * 10 or 20. MODIFY_TERRAIN's target_id is the terrain id.
 * PICKUP and DROP are every player's. Range is Chebyshev
 * distance at most 1. DROP's cell has no positioned entity.
 */

#ifndef PROTOCOL_QUEUE_H
#define PROTOCOL_QUEUE_H

#include "common.h"

#include <stddef.h>

#define PROTO_QUEUE_MAGIC PROTO_FOURCC('Q', 'U', 'E', '1')
#define PROTO_QUEUE_CAP 256u

/* PAUSE and UNPAUSE. Offered only when game.conf pause is on or
 * gm. x, y, and target_id are 0. A paused tick publishes unpause
 * and still publishes kick, destroy, scan, create, and
 * modify-terrain for a game master. It withholds the other player
 * commands. ENTER and LEAVE still apply. The old RIGHT and LEFT
 * test ids used these numbers.
 */
#define PROTO_ACTION_PAUSE 1u
#define PROTO_ACTION_UNPAUSE 2u
#define PROTO_ACTION_ENTER 3u
#define PROTO_ACTION_LEAVE 4u
#define PROTO_ACTION_W 5u /* up, +y */
#define PROTO_ACTION_A 6u /* left, -x */
#define PROTO_ACTION_S 7u /* down, -y */
#define PROTO_ACTION_D 8u /* right, +x */
#define PROTO_ACTION_HARVEST 9u /* ruleset6, entity in target_id */
#define PROTO_ACTION_DEPOSIT 10u /* ruleset6, carried item in target_id; x and y are 0 */
#define PROTO_ACTION_KICK 11u /* ruleset6 game master; cell in x, y */
#define PROTO_ACTION_DESTROY 12u /* ruleset6 game master; cell in x, y */
#define PROTO_ACTION_CREATE 13u /* ruleset6 game master; cell in x, y; designation in target_id */
#define PROTO_ACTION_MODIFY_TERRAIN 14u /* ruleset6 game master; cell in x, y; terrain in target_id */
#define PROTO_ACTION_PICKUP 15u /* ruleset6; ground item in target_id; cell in x, y */
#define PROTO_ACTION_DROP 16u /* ruleset6; carried item in target_id; cell in x, y */
/* Offered to a game master while game.conf simulation_trace is on.
 * TRACE_MODE target_id is 0 off, 1 unfiltered, 2 on-for-entity.
 * TRACE_TARGET target_id is the actor or entity to keep. Zero is
 * rejected. Neither command changes the map. x and y are 0.
 */
#define PROTO_ACTION_TRACE_MODE 17u
#define PROTO_ACTION_TRACE_TARGET 18u
/* Marker only. The s-expression is one session capability annex,
 * not this slot and not an ACTIONS id. reserved1 is that annex
 * index. The client never sends it.
 */
#define PROTO_ACTION_CAPABILITY 19u
/* Game master birth. Opcode stays 20 so communication still queues
 * it only when that caste's socket is registered, and still stamps
 * reserved1 with the owner agent account. caste.id is target_id.
 * Cell is x, y. The living designation is the last two resume-token
 * bytes, little-endian. The client keeps its player: prefix and
 * counts those two bytes in token_len. A token of length 2 is only
 * the designation. Not CREATE, and not a host command.
 */
#define PROTO_ACTION_SPAWNUNIT 20u
/* Game master. Cell in x, y. target_id is 0. The readout is a
 * PROTO_VIEW_TEXT frame, not this slot and not the resume token.
 */
#define PROTO_ACTION_SCAN 21u
/* Not a client action. Communication posts it when a caste socket
 * registers. target_id is caste.id. reserved1 is that socket's agent
 * account. The ruleset writes owner_account on living units of that
 * caste. No map change and no result frame.
 */
#define PROTO_ACTION_CLAIM 22u
/* Game master. Cell in x, y. target_id is 0. One living body on
 * that cell. The result target stays 0, so communication does not
 * close a socket.
 */
#define PROTO_ACTION_DEATH 23u
/* Ruleset 6. An item id held by a hall, a dead player, or a dead
 * unit within Chebyshev 1. The item moves into the actor's pack.
 * x and y are 0. A living pack is not a source.
 */
#define PROTO_ACTION_WITHDRAW 24u

/* Counted prefix of resume_token. A client command is 1..this. */
#define PROTO_RESUME_TOKEN_MAX 64u

static inline int proto_resume_token_ok(uint16_t token_len)
{
	return token_len >= 1u && token_len <= PROTO_RESUME_TOKEN_MAX;
}

typedef struct proto_action {
	uint64_t seq;
	uint64_t actor_id;
	uint16_t action_id;
	uint16_t token_len; /* 1..PROTO_RESUME_TOKEN_MAX on a client command */
	uint32_t reserved1;
	int32_t x;
	int32_t y;
	uint64_t target_id;
	uint8_t resume_token[PROTO_RESUME_TOKEN_MAX];
} proto_action;

typedef struct proto_action_queue {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint64_t session_id;
	uint32_t capacity; /* PROTO_QUEUE_CAP */
	uint32_t dropped;
	uint32_t write_index; /* comm thread */
	uint32_t read_index; /* sim */
	uint32_t max_occupancy; /* producer, sticky high-water */
	uint32_t last_threshold; /* logger, 0/5/10/25/50/75/90/95/100 */
	proto_action slot[PROTO_QUEUE_CAP];
} proto_action_queue;

/* One record per session, beside the queue, not in every slot.
 * Communication writes it under the session mutex when it queues
 * ENTER. Simulation reads it when it applies that ENTER.
 * spawn_len 0 and have_spawn 0 mean the simulation default.
 * have_spawn 1 is one absolute world cell in world_x and world_y,
 * and spawn_len stays 0. spawn[] is a leaf-local string.
 * caste_len is 0 in this cut. identity_kind is proto_identity_kind
 * in map/map.h. Bytes past each length are 0. reserved0 is the
 * game-master flag.
 */
typedef struct proto_enter {
	uint16_t spawn_len;
	uint16_t identity_kind;
	uint16_t caste_len;
	uint16_t reserved0;
	uint64_t family_id;
	uint64_t actor_id;
	uint8_t singleton;
	uint8_t have_spawn;
	uint8_t pad[6];
	char spawn[56];
	int32_t world_x;
	int32_t world_y;
	char caste[32];
} proto_enter;

_Static_assert(offsetof(struct proto_action_queue, max_occupancy) == 32u,
	       "queue high water");
_Static_assert(offsetof(struct proto_action_queue, last_threshold) == 36u,
	       "queue threshold");
_Static_assert(offsetof(struct proto_action_queue, slot) == 40u, "queue slots");
_Static_assert(sizeof(struct proto_action_queue) == 26664u, "queue size");
_Static_assert(sizeof(struct proto_action) == 104u, "action slot");
_Static_assert(offsetof(struct proto_action, token_len) == 18u, "token len");
_Static_assert(offsetof(struct proto_action, resume_token) == 40u, "token bytes");
_Static_assert(PROTO_RESUME_TOKEN_MAX == 64u, "token cap");
_Static_assert(sizeof(struct proto_enter) == 128u, "enter annex");
_Static_assert(offsetof(struct proto_enter, have_spawn) == 25u, "have_spawn");
_Static_assert(offsetof(struct proto_enter, spawn) == 32u, "spawn text");
_Static_assert(offsetof(struct proto_enter, world_x) == 88u, "world x");
_Static_assert(offsetof(struct proto_enter, world_y) == 92u, "world y");
_Static_assert(offsetof(struct proto_enter, caste) == 96u, "caste");

#endif
