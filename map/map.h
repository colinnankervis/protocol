/* Map chunk. The live cache image in the memfd that communication
 * copies is one concatenated image: a MAP6 header, then the cells,
 * then the objects, then the proto_map6_* trailer. The disk file
 * is one STR6 store at the map path. Section 1 is a MAP6 cells
 * image. Section 2 is an OBJ6 entity image. The ruleset projects
 * the live image from that set.
 *
 * The live cache is a MAP6 header plus cell_count proto_map6_cell
 * records. It reuses the reserved word as the live count of objects
 * that have a position. A fixed trailer after the reserved object
 * slots carries sim_tick, the name and component summary, that
 * tick's result records, and the affordance block. The trailer
 * symbols are proto_map6_*.
 *
 * proto_map_chunk is the 32-byte prefix used to read generation.
 * On a MAP6 image that field is at offset 8. proto_map_cell is the
 * 16-byte view cell. proto_map_object is the 40-byte published
 * object. PROTO_MAP_VERSION is the startup log value.
 *
 * The simulation is the only writer of cells and objects. The
 * communication daemon reads the cache. It copies one image when
 * the map seqlock is even and unchanged across the copy. The copy
 * starts at the published front_offset. It does not take the chunk
 * lock to build a view.
 *
 * The memfd holds three copies of that image (Front, Back, Flush).
 * The published nbytes is one copy. front_offset selects it.
 * game.conf flush=off writes nothing. flush=on writes one STR6
 * file at the map path: a section directory, then the MAP6 cells
 * and the OBJ6 entities. The write is path.tmp, an fsync, and a
 * rename over that path. A missing flush key is off. The value
 * objects is not accepted. Any other magic fails the load. The
 * affordance block is not in the file.
 * MySQL is not on that path.
 * The later store-push claim table is lock/lock.h. This cut does
 * not take it. There is no map process and no lock process.
 * docs/architecture/control-region.md and
 * docs/architecture/ruleset.md.
 *
 * Fog of war is not a field. Hidden units are omitted by the
 * communication daemon when it builds a view. An admin tool on the
 * simulation host may map this layout. A player client does not.
 */

#ifndef PROTOCOL_MAP_H
#define PROTOCOL_MAP_H

#include "common.h"
#include "queue/queue.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>

/* Chunk version logged at startup. The shared layout version in
 * common.h stays 1.
 */
#define PROTO_MAP_VERSION 2u

/* terrain_id values. Movement into water or mountain is rejected.
 * Coast, plains, and forest are walkable.
 */
#define PROTO_TERRAIN_WATER 1u
#define PROTO_TERRAIN_COAST 2u
#define PROTO_TERRAIN_PLAINS 3u
#define PROTO_TERRAIN_FOREST 4u
#define PROTO_TERRAIN_MOUNTAIN 5u

/* A player object's id is this base plus the account id. Objects
 * stored in a map file use ids below the base, so a player cannot
 * take over a scenery object.
 */
#define PROTO_PLAYER_OBJECT_BASE (1ull << 32)

enum proto_map_flags {
	PROTO_MAP_DIRTY = 1u << 0,
	PROTO_MAP_PAUSED = 1u << 1, /* cache header; not stored */
	PROTO_MAP_PAUSE_GM = 1u << 2, /* pause_mode 2; cache header; not stored */
	PROTO_MAP_TRACE = 1u << 3, /* trace_config; cache header; not stored */
	PROTO_MAP_PAUSE_ANY = 1u << 4 /* pause_mode 1; cache header; not stored */
};

/* 32 bytes. generation is at offset 8 and cell_count is at offset 20.
 * A MAP6 image uses proto_map6_chunk. Its object count is at offset 32.
 */
typedef struct proto_map_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint64_t generation;
	uint32_t flags;
	uint32_t cell_count;
	/* object_count is at offset 24. A published MAP6 image stores
	 * the positioned-object count in proto_map6_chunk at offset 32.
	 */
	union {
		uint32_t object_count;
		uint32_t objects_reserved;
	};
} proto_map_chunk;

/* Follows the chunk header, cell_count times. flags holds inherent
 * cell properties. Zero means none. A later property uses this word
 * instead of growing the record again.
 */
typedef struct proto_map_cell {
	int32_t x;
	int32_t y;
	uint32_t material_id;
	uint32_t flags;
} proto_map_cell;

/* Follows the cells, object_count times. The record is 40 bytes.
 * A 24-byte object does not parse. flags remains at offset 20.
 * agent_mark 0 means the three vital bytes and actor_id are absent.
 * This record does not carry quantity or inventory.
 */
/* agent_mark 0 means this object has no vitals. health, thirst,
 * hunger, actor_id, and caste_id are then 0. agent_mark 1 means
 * the body carries PROTO_COMP_VITALS and PROTO_COMP_IDENTITY. A
 * vital may be 0 while the mark is 1. actor_id is the login
 * account for a player and the unit actor id for a caste unit.
 * caste_id is caste.id, or 0 when the body is not a caste unit.
 * flags bit 0 is PROTO_OBJECT_TAKES_ONE. It is no longer published.
 * Room is the container pack's count against cap. flags bit 1 is
 * PROTO_OBJECT_CARRIED. A carried player or agent is published
 * at the positioned holder's cell so the view can center there.
 * The body does not occupy that cell. flags bit 2 is
 * PROTO_OBJECT_GM. A player with the game-master role sets it.
 */
enum proto_object_flags {
	PROTO_OBJECT_TAKES_ONE = 1u,
	PROTO_OBJECT_CARRIED = 2u,
	PROTO_OBJECT_GM = 4u
};

/* Hall and bag packs use this bit on the cargo key so the key
 * cannot equal an account or a unit actor id. The wire container
 * section uses the plain object id.
 */
#define PROTO_CARGO_CONTAINER_BIT (1ull << 34)

static inline uint64_t proto_cargo_container_key(uint64_t object_id)
{
	return object_id | (uint64_t)PROTO_CARGO_CONTAINER_BIT;
}

typedef struct proto_map_object {
	uint64_t object_id;
	int32_t x;
	int32_t y;
	uint32_t designation_id;
	uint32_t flags;
	uint8_t agent_mark;
	uint8_t health;
	uint8_t thirst;
	uint8_t hunger;
	uint32_t caste_id;
	uint64_t actor_id;
} proto_map_object;

_Static_assert(sizeof(struct proto_map_chunk) == 32u, "map chunk header");
_Static_assert(sizeof(struct proto_map_cell) == 16u, "map cell");
_Static_assert(sizeof(struct proto_map_object) == 40u, "map object");
_Static_assert(offsetof(struct proto_map_object, agent_mark) == 24u, "agent mark");
_Static_assert(offsetof(struct proto_map_object, caste_id) == 28u, "object caste");
_Static_assert(offsetof(struct proto_map_object, actor_id) == 32u, "object actor");
_Static_assert(offsetof(struct proto_map_cell, flags) == 12u, "cell flags");
_Static_assert(offsetof(struct proto_map_object, flags) == 20u, "object flags");
_Static_assert(offsetof(struct proto_map_chunk, generation) == 8u, "generation");
_Static_assert(offsetof(struct proto_map_chunk, cell_count) == 20u, "cell count");
_Static_assert(offsetof(struct proto_map_chunk, object_count) == 24u, "count word");

/* One OBJ6 entity prefix. comp_count components follow on disk
 * with no gap. reserved is 0. The on-disk prefix is
 * PROTO_OBJ6_ENTITY_BYTES (12). This struct has a uint64, so
 * natural alignment adds tail padding and sizeof is not the
 * stride. Read the three fields. Do not memcpy the struct over
 * the record.
 * A component is proto_comp_hdr, then size payload bytes.
 * Writers round size up to a multiple of 4 and fill the pad
 * with zeros. Readers skip size bytes and do not require the
 * pad to be zero.
 *
 * POSITION (1): int32 x, int32 y. size 8.
 * KIND (2): uint32 designation_id. size 4.
 * NAME (3): uint16 len, then len bytes, then zeros through size.
 *   len does not include the pad. len is at most PROTO_MAP6_NAME_MAX.
 * QUANTITY (4): int32. size 4.
 * CAPACITY (5): int32. size 4.
 * INVENTORY (6): uint32 count, then count uint64 entity ids.
 *   size is 4 + 8 * count.
 * ACCOUNT (7): uint64 account id. size 8. This binds the entity
 *   to the login account. Kind remains the designation.
 * VITALS (8): uint8 health, thirst, hunger, reserved. size 4.
 *   Present only on a living agent body, together with IDENTITY.
 * IDENTITY (9): kind, singleton, caste_len, caste_id, family_id,
 *   actor_id, caste[32]. size 56. caste_id is caste.id, or 0.
 *   family_id stays 0. OBJ6 stores this record. kind is
 *   proto_identity_kind. A unit is PROTO_IDENTITY_AGENT. Absent
 *   on deer, halls, items, terrain, and a corpse.
 */
#define PROTO_MAP6_NAME_MAX 32u

enum proto_comp_type {
	PROTO_COMP_POSITION = 1,
	PROTO_COMP_KIND = 2,
	PROTO_COMP_NAME = 3,
	PROTO_COMP_QUANTITY = 4,
	PROTO_COMP_CAPACITY = 5,
	PROTO_COMP_INVENTORY = 6,
	PROTO_COMP_ACCOUNT = 7,
	PROTO_COMP_VITALS = 8,
	PROTO_COMP_IDENTITY = 9
};

enum proto_identity_kind {
	PROTO_IDENTITY_PLAYER = 1,
	PROTO_IDENTITY_AGENT = 2,
	PROTO_IDENTITY_FAMILY = 3
};

typedef struct proto_comp_vitals {
	uint8_t health;
	uint8_t thirst;
	uint8_t hunger;
	uint8_t reserved;
} proto_comp_vitals;

typedef struct proto_comp_identity {
	uint8_t kind;
	uint8_t singleton;
	uint16_t caste_len;
	uint32_t caste_id; /* caste.id, or 0. Not family_id. */
	uint64_t family_id; /* stays 0. OBJ6 stores this 56-byte record. */
	uint64_t actor_id;
	char caste[32];
} proto_comp_identity;

_Static_assert(sizeof(struct proto_comp_vitals) == 4u, "vitals");
_Static_assert(sizeof(struct proto_comp_identity) == 56u, "identity");
_Static_assert(offsetof(struct proto_comp_identity, caste_id) == 4u, "identity caste");
_Static_assert(offsetof(struct proto_comp_identity, family_id) == 8u, "identity family");

#define PROTO_OBJ6_ENTITY_BYTES 12u

typedef struct proto_obj6_entity {
	uint64_t object_id;
	uint16_t comp_count;
	uint16_t reserved;
} proto_obj6_entity;

typedef struct proto_comp_hdr {
	uint16_t type;
	uint16_t size;
} proto_comp_hdr;

/* Reserved object slots in the published cache, including live
 * positioned objects. The trailer starts after this many
 * proto_map_object records, not after object_count.
 */
#define PROTO_MAP6_OBJECT_CAP 512u

/* Result slots in the published cache. The live prefix is the
 * newest applied results and can span later ticks. The ruleset
 * drops the oldest once the prefix reaches this keep. Communication
 * remembers one send per socket so a later tick does not repeat it.
 */
#define PROTO_MAP6_RESULT_CAP 512u
#define PROTO_MAP6_RESULT_KEEP 64u

/* Cache trailer header. proto_map6_pub[PROTO_MAP6_OBJECT_CAP]
 * follows, then proto_map6_result[PROTO_MAP6_RESULT_CAP], then
 * one proto_map6_cargos block. The affordance block is not in
 * the image. Offers are built where the 9x9 is stitched.
 * pub_count and result_count are the live prefixes. A pub
 * record is a positioned entity, or a carried player or agent
 * at the positioned holder's cell. quantity or capacity is
 * INT32_MIN when that component is absent. account_id is 0
 * when the entity is not a player. Other contained items have no
 * position and are absent here and from the object array.
 *
 * proto_map6_affords remains the in-memory shape of one actor's
 * offers. It is not written to the STR6 file and it is not
 * copied into the leaf image. actor_id is the player account
 * or the unit actor id (PROTO_UNIT_ACTOR_BASE plus the object
 * id). A target with entity_id 0 is the cell (x, y). Harvest
 * sets entity_id and that entity's cell. Deposit sets entity_id
 * to the carried item and x, y to the hall cell. Range is
 * torus Chebyshev distance at most 1.
 *
 * The cargo block follows the results. It is derived cache,
 * not part of the STR6 file. A pack's account_id is the actor
 * id. For a player that id is the account. A unit pack uses
 * the unit actor id and appears once that body has held an
 * item. A hall or a bag pack uses proto_cargo_container_key.
 * Fill order is players, units, halls, bags. A pack that does
 * not fit in PROTO_MAP6_CARGO_PACKS is absent. A carried player
 * or agent is the object-array exception above. Every other
 * contained item is absent from the object array and from
 * proto_map6_pub.
 *
 * proto_map6_publish follows the cargo block. It is derived
 * cache, not part of the STR6 file. kind 0 is a full snapshot.
 * kind 1 is a delta. Communication copies ops onto
 * PROTO_VIEW_DELTA and does not read the codes.
 */
#define PROTO_MAP6_AFFORD_ACTORS 256u
#define PROTO_MAP6_AFFORD_ACTIONS 16u
#define PROTO_MAP6_AFFORD_TARGETS 8u
typedef struct proto_map6_tail {
	uint64_t sim_tick;
	uint32_t pub_count;
	uint32_t result_count;
	uint64_t world_version; /* not generation, not sim_tick */
} proto_map6_tail;

typedef struct proto_map6_pub {
	uint64_t object_id;
	uint64_t account_id;
	int32_t x;
	int32_t y;
	uint32_t designation_id;
	int32_t quantity;
	int32_t capacity;
	uint32_t inventory_count;
	uint32_t inventory_cap;
	uint16_t name_len;
	uint16_t reserved;
	char name[PROTO_MAP6_NAME_MAX];
	uint64_t agent_version; /* player or unit counter, else 0 */
} proto_map6_pub;

/* One applied action in the tick that published this image.
 * result_code is proto_result_code in view/view.h. detail is the
 * terrain id when movement is rejected for terrain, and 0
 * otherwise. target_id is 0 when the action had no target.
 * token_len and resume_token are copied from the applied slot.
 * They are not interpreted. Bytes past token_len are 0.
 * world_version and agent_version are the counters after the
 * action. agent_version is the acting agent's counter.
 * Same layout as proto_view_result.
 */
typedef struct proto_map6_result {
	uint64_t seq;
	uint64_t actor_id;
	uint64_t target_id;
	uint16_t action_id;
	uint16_t result_code;
	uint32_t detail;
	uint16_t token_len;
	uint16_t reserved;
	uint32_t reserved1; /* 0 RESULT; 1 capability REJECT, result_code is the reason */
	uint8_t resume_token[PROTO_RESUME_TOKEN_MAX];
	uint64_t world_version;
	uint64_t agent_version;
} proto_map6_result;

/* One legal target. entity_id 0 names the cell (x, y). Harvest
 * sets entity_id and that entity's cell. Deposit sets entity_id
 * to the carried item, which has no cell, and sets x, y to the
 * hall cell.
 */
typedef struct proto_afford_target {
	uint64_t entity_id;
	int32_t x;
	int32_t y;
} proto_afford_target;

typedef struct proto_map6_afford_action {
	uint16_t action_id;
	uint16_t target_count;
	uint32_t reserved;
	struct proto_afford_target targets[PROTO_MAP6_AFFORD_TARGETS];
} proto_map6_afford_action;

typedef struct proto_map6_afford_actor {
	uint64_t actor_id;
	uint16_t action_count;
	uint16_t reserved0;
	uint32_t reserved1;
	struct proto_map6_afford_action actions[PROTO_MAP6_AFFORD_ACTIONS];
} proto_map6_afford_actor;

typedef struct proto_map6_affords {
	uint32_t actor_count;
	uint32_t reserved;
	struct proto_map6_afford_actor actors[PROTO_MAP6_AFFORD_ACTORS];
} proto_map6_affords;

/* ECS_INV_CAP. Not a new cap. */
#define PROTO_MAP6_CARGO_CAP 8u
/* Cap on packs. A player always has one. A unit has one after it has held an item. */
#define PROTO_MAP6_CARGO_PACKS 256u

typedef struct proto_map6_cargo_item {
	uint64_t object_id;
	uint32_t designation_id;
	int32_t quantity;
	uint16_t name_len;
	uint16_t reserved; /* 0 */
	char name[PROTO_MAP6_NAME_MAX]; /* 32 bytes, offset 20 */
} proto_map6_cargo_item;

typedef struct proto_map6_cargo_pack {
	uint64_t account_id;
	uint32_t count;
	uint32_t cap; /* always PROTO_MAP6_CARGO_CAP */
	struct proto_map6_cargo_item items[PROTO_MAP6_CARGO_CAP];
} proto_map6_cargo_pack;

typedef struct proto_map6_cargos {
	uint32_t pack_count;
	uint32_t reserved; /* 0 */
	struct proto_map6_cargo_pack packs[PROTO_MAP6_CARGO_PACKS];
} proto_map6_cargos;

/* Cache record after the cargo block. Not part of the STR6 file.
 * FULL means the next wire view is a snapshot. DELTA means the
 * ops are the body of PROTO_VIEW_DELTA. op_bytes is the live
 * prefix of ops. agent_version on the wire is filled per observer.
 */
#define PROTO_PUBLISH_FULL 0u
#define PROTO_PUBLISH_DELTA 1u
#define PROTO_DELTA_MAX 8192u

typedef struct proto_map6_publish {
	uint32_t kind;
	uint32_t op_count;
	uint64_t base_world_version;
	uint64_t world_version;
	uint32_t op_bytes;
	uint32_t reserved; /* 0 */
	uint8_t ops[PROTO_DELTA_MAX];
} proto_map6_publish;

_Static_assert(offsetof(struct proto_obj6_entity, comp_count) == 8u, "comp count");
_Static_assert(offsetof(struct proto_obj6_entity, reserved) == 10u, "entity reserved");
_Static_assert(PROTO_OBJ6_ENTITY_BYTES == 12u, "on-disk entity prefix");
_Static_assert(sizeof(struct proto_comp_hdr) == 4u, "component header");
_Static_assert(sizeof(struct proto_map6_tail) == 24u, "map6 tail");
_Static_assert(offsetof(struct proto_map6_tail, world_version) == 16u, "map6 world");
_Static_assert(sizeof(struct proto_map6_pub) == 88u, "map6 pub");
_Static_assert(offsetof(struct proto_map6_pub, name) == 48u, "pub name");
_Static_assert(offsetof(struct proto_map6_pub, agent_version) == 80u, "pub agent");
_Static_assert(sizeof(struct proto_map6_result) == 120u, "map6 result");
_Static_assert(PROTO_MAP6_RESULT_KEEP <= PROTO_MAP6_RESULT_CAP, "result keep");
_Static_assert(offsetof(struct proto_map6_result, resume_token) == 40u,
	       "map6 result token");
_Static_assert(offsetof(struct proto_map6_result, world_version) == 104u,
	       "map6 result world");
_Static_assert(offsetof(struct proto_map6_result, agent_version) == 112u,
	       "map6 result agent");
_Static_assert(sizeof(struct proto_afford_target) == 16u, "afford target");
_Static_assert(sizeof(struct proto_map6_afford_action) == 136u, "afford action");
_Static_assert(sizeof(struct proto_map6_afford_actor) == 2192u, "afford actor");
_Static_assert(sizeof(struct proto_map6_affords) == 561160u, "afford block");
_Static_assert(PROTO_MAP6_AFFORD_ACTORS == 256u, "afford actors");
_Static_assert(sizeof(struct proto_map6_cargo_item) == 56u, "cargo item");
_Static_assert(offsetof(struct proto_map6_cargo_item, name) == 20u, "cargo name");
_Static_assert(sizeof(struct proto_map6_cargo_pack) == 464u, "cargo pack");
_Static_assert(offsetof(struct proto_map6_cargo_pack, items) == 16u, "cargo items");
_Static_assert(sizeof(struct proto_map6_cargos) == 118792u, "cargo block");
_Static_assert(offsetof(struct proto_map6_cargos, packs) == 8u, "cargo packs");
_Static_assert(sizeof(struct proto_map6_publish) == 8224u, "publish block");
_Static_assert(offsetof(struct proto_map6_publish, base_world_version) == 8u,
	       "publish base");
_Static_assert(offsetof(struct proto_map6_publish, ops) == 32u, "publish ops");
_Static_assert(PROTO_MAP6_CARGO_CAP == 8u, "cargo cap");
_Static_assert(PROTO_MAP6_CARGO_PACKS == 256u, "cargo packs cap");
_Static_assert(PROTO_MAP6_OBJECT_CAP == 512u, "map6 object slots");

/* STR6 store. Section 1 is a MAP6 cells image. Section 2 is an
 * OBJ6 entity image. The live ruleset accepts this magic.
 */
#define PROTO_STORE6_MAGIC PROTO_FOURCC('S', 'T', 'R', '6')
#define PROTO_STORE6_VERSION 1u
#define PROTO_STORE6_CELLS 1u
#define PROTO_STORE6_ENTITIES 2u

typedef struct proto_store6_hdr {
	uint32_t magic;
	uint16_t version;
	uint16_t section_count;
	uint32_t flags;
	uint32_t reserved;
} proto_store6_hdr;

typedef struct proto_store6_section {
	uint16_t type;
	uint16_t reserved0;
	uint32_t reserved1;
	uint64_t offset;
	uint64_t length;
} proto_store6_section;

#define PROTO_MAP6_MAGIC PROTO_FOURCC('M', 'A', 'P', '6')
#define PROTO_MAP6_VERSION 1u

/* 40 bytes. world_gen is the world-instance identity. It is set
 * when the store is loaded and is not changed by a tick.
 */
typedef struct proto_map6_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint64_t generation;
	uint64_t world_gen;
	uint32_t flags;
	uint32_t cell_count;
	/* File cells section stores 0. The live cache reuses the
	 * word as the positioned-object count.
	 */
	union {
		uint32_t object_count;
		uint32_t objects_reserved;
	};
	uint32_t reserved1;
} proto_map6_chunk;

/* 24 bytes. watermark is the sim_tick of the last write.
 * terrain_id 0 is not used in a world store.
 */
typedef struct proto_map6_cell {
	int32_t x;
	int32_t y;
	uint32_t terrain_id;
	uint32_t flags;
	uint64_t watermark;
} proto_map6_cell;

#define PROTO_OBJ6_MAGIC PROTO_FOURCC('O', 'B', 'J', '6')
#define PROTO_OBJ6_VERSION 1u

/* 24-byte OBJ6 entity header. Each entity is a proto_obj6_entity
 * prefix followed by PROTO_COMP_* records.
 */
typedef struct proto_obj6_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t entity_count;
	uint32_t generation;
	uint32_t reserved1;
	uint32_t reserved2;
} proto_obj6_chunk;

/* Prepared test world is 200 by 200. A larger count fails the load. */
#define PROTO_MAP6_SIDE_MAX 200u
#define PROTO_MAP6_CELL_CAP (PROTO_MAP6_SIDE_MAX * PROTO_MAP6_SIDE_MAX)

/* Live ruleset6 cache. MAP6 header and cells, then the object
 * slots and the proto_map6_* trailer (tail, pubs, results,
 * cargos, publish). The affordance block stays in RAM.
 */
static inline size_t proto_map6_image_bytes(uint32_t cell_count)
{
	return sizeof(struct proto_map6_chunk) +
	       (size_t)cell_count * sizeof(struct proto_map6_cell) +
	       (size_t)PROTO_MAP6_OBJECT_CAP * sizeof(struct proto_map_object) +
	       sizeof(struct proto_map6_tail) +
	       (size_t)PROTO_MAP6_OBJECT_CAP * sizeof(struct proto_map6_pub) +
	       (size_t)PROTO_MAP6_RESULT_CAP * sizeof(struct proto_map6_result) +
	       sizeof(struct proto_map6_cargos) +
	       sizeof(struct proto_map6_publish);
}

_Static_assert(sizeof(struct proto_store6_hdr) == 16u, "store6 header");
_Static_assert(sizeof(struct proto_store6_section) == 24u, "store6 section");
_Static_assert(sizeof(struct proto_map6_chunk) == 40u, "map6 chunk");
_Static_assert(offsetof(struct proto_map6_chunk, generation) == 8u, "map6 generation");
_Static_assert(offsetof(struct proto_map6_chunk, world_gen) == 16u, "map6 world");
_Static_assert(offsetof(struct proto_map6_chunk, flags) == 24u, "map6 flags");
_Static_assert(offsetof(struct proto_map6_chunk, cell_count) == 28u, "map6 cells");
_Static_assert(offsetof(struct proto_map6_chunk, objects_reserved) == 32u, "map6 reserved");
_Static_assert(sizeof(struct proto_map6_cell) == 24u, "map6 cell");
_Static_assert(offsetof(struct proto_map6_cell, terrain_id) == 8u, "map6 terrain");
_Static_assert(offsetof(struct proto_map6_cell, flags) == 12u, "map6 cell flags");
_Static_assert(offsetof(struct proto_map6_cell, watermark) == 16u, "map6 watermark");
_Static_assert(sizeof(struct proto_obj6_chunk) == 24u, "obj6 chunk");
_Static_assert(PROTO_MAP6_CELL_CAP == 40000u, "map6 cell cap");

/* Disk scaffold. This is the file named scaffold in the store
 * directory. It is not the scaffold memfd and it is not an STR6.
 * Images, sequence, present, front, and the owner stay out of it.
 * Neighbors are computed from leaves_wide. Branch id is computed
 * from branch_tile. Previews follow this header: leaves_wide
 * squared records of PROTO_SCAFFOLD6_PREVIEW terrain bytes, leaf
 * index ly * leaves_wide + lx, coarse y = 0 first.
 */
#define PROTO_SCAFFOLD6_MAGIC PROTO_FOURCC('S', 'C', 'F', '6')
#define PROTO_SCAFFOLD6_VERSION 1u
#define PROTO_SCAFFOLD6_PREVIEW 100u

typedef struct proto_scaffold6_hdr {
	uint32_t magic;
	uint16_t version;
	uint16_t side;
	uint64_t seed;
	uint16_t leaves_wide;
	uint16_t branch_tile;
	uint32_t reserved;
} proto_scaffold6_hdr;

_Static_assert(sizeof(struct proto_scaffold6_hdr) == 24u, "scaffold6 header");
_Static_assert(offsetof(struct proto_scaffold6_hdr, magic) == 0u, "scaffold6 magic");
_Static_assert(offsetof(struct proto_scaffold6_hdr, version) == 4u, "scaffold6 version");
_Static_assert(offsetof(struct proto_scaffold6_hdr, side) == 6u, "scaffold6 side");
_Static_assert(offsetof(struct proto_scaffold6_hdr, seed) == 8u, "scaffold6 seed");
_Static_assert(offsetof(struct proto_scaffold6_hdr, leaves_wide) == 16u, "scaffold6 wide");
_Static_assert(offsetof(struct proto_scaffold6_hdr, branch_tile) == 18u, "scaffold6 tile");
_Static_assert(offsetof(struct proto_scaffold6_hdr, reserved) == 20u, "scaffold6 reserved");
_Static_assert(PROTO_SCAFFOLD6_PREVIEW == 100u, "scaffold6 preview");

/* Scaffold memfd. Distinct from the SCF6 disk file. Simulation
 * writes it. Communication maps it read-only. map[0].nbytes is
 * the length of this file. map[0].front_offset stays 0. Each
 * leaf has its own sequence, present, front, and owner.
 * Images are leaf-local MAP6 caches. World coordinates are
 * local plus (lx * side, ly * side).
 */
#define PROTO_SCAFFOLD_MEM_MAGIC PROTO_FOURCC('S', 'C', 'M', '6')
#define PROTO_SCAFFOLD_MEM_VERSION 1u
#define PROTO_SCAFFOLD_PAGE 4096u
#define PROTO_SCAFFOLD_COPIES 3u
#define PROTO_SCAFFOLD_WORKERS 16u
#define PROTO_SCAFFOLD_LEAVES 16u

typedef struct proto_scaffold_mem_hdr {
	uint32_t magic;
	uint16_t version;
	uint16_t side;
	uint16_t leaves_wide;
	uint16_t branch_tile;
	uint16_t worker_count;
	uint16_t reserved0;
	uint64_t seed;
	uint32_t leaf_count;
	uint32_t stride;
	uint64_t images_off;
} proto_scaffold_mem_hdr;

typedef struct proto_scaffold_leaf {
	uint32_t sequence;
	uint32_t present;
	uint32_t front;
	uint32_t owner;
	uint32_t phase;
	uint32_t reserved;
	uint8_t preview[PROTO_SCAFFOLD6_PREVIEW];
	uint8_t pad[4];
} proto_scaffold_leaf;

_Static_assert(sizeof(struct proto_scaffold_mem_hdr) == 40u, "scaffold mem hdr");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, magic) == 0u, "scm magic");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, version) == 4u, "scm version");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, side) == 6u, "scm side");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, leaves_wide) == 8u, "scm wide");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, branch_tile) == 10u, "scm tile");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, worker_count) == 12u, "scm workers");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, seed) == 16u, "scm seed");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, leaf_count) == 24u, "scm leaves");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, stride) == 28u, "scm stride");
_Static_assert(offsetof(struct proto_scaffold_mem_hdr, images_off) == 32u, "scm images");
_Static_assert(sizeof(struct proto_scaffold_leaf) == 128u, "scaffold leaf");
_Static_assert(offsetof(struct proto_scaffold_leaf, sequence) == 0u, "leaf sequence");
_Static_assert(offsetof(struct proto_scaffold_leaf, present) == 4u, "leaf present");
_Static_assert(offsetof(struct proto_scaffold_leaf, front) == 8u, "leaf front");
_Static_assert(offsetof(struct proto_scaffold_leaf, owner) == 12u, "leaf owner");
_Static_assert(offsetof(struct proto_scaffold_leaf, phase) == 16u, "leaf phase");
_Static_assert(offsetof(struct proto_scaffold_leaf, preview) == 24u, "leaf preview");

static inline uint32_t proto_scaffold_stride(size_t image_bytes)
{
	size_t page = PROTO_SCAFFOLD_PAGE;

	return (uint32_t)((image_bytes + page - 1u) & ~(page - 1u));
}

static inline uint64_t proto_scaffold_images_off(void)
{
	size_t dir = sizeof(struct proto_scaffold_mem_hdr) +
		     (size_t)PROTO_SCAFFOLD_LEAVES * sizeof(struct proto_scaffold_leaf);
	size_t page = PROTO_SCAFFOLD_PAGE;

	return (uint64_t)((dir + page - 1u) & ~(page - 1u));
}

static inline size_t proto_scaffold_mem_bytes(uint32_t stride)
{
	return (size_t)proto_scaffold_images_off() +
	       (size_t)PROTO_SCAFFOLD_LEAVES * (size_t)PROTO_SCAFFOLD_COPIES * stride;
}

static inline void *proto_scaffold_image(void *base, uint32_t index, uint32_t which)
{
	struct proto_scaffold_mem_hdr *hdr = base;
	unsigned char *p = base;

	return p + hdr->images_off +
	       ((size_t)index * PROTO_SCAFFOLD_COPIES + which) * hdr->stride;
}

/* Queue slab memfd. One proto_action_queue per leaf, plus one
 * process-shared wake per worker. Communication enqueues.
 * The owning worker is the only reader. The master creates
 * the memfd empty. Simulation initializes the locks.
 */
#define PROTO_QUEUE_SLAB_MAGIC PROTO_FOURCC('Q', 'S', 'L', '6')
#define PROTO_QUEUE_SLAB_VERSION 2u

typedef struct proto_worker_wake {
	pthread_mutex_t mu;
	pthread_cond_t cv;
} proto_worker_wake;

typedef struct proto_leaf_queue {
	pthread_mutex_t mu;
	struct proto_action_queue queue;
} proto_leaf_queue;

typedef struct proto_queue_slab {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t leaf_count;
	uint32_t worker_count;
	struct proto_worker_wake wake[PROTO_SCAFFOLD_WORKERS];
	struct proto_leaf_queue leaf[PROTO_SCAFFOLD_LEAVES];
} proto_queue_slab;

_Static_assert(offsetof(struct proto_queue_slab, magic) == 0u, "slab magic");
_Static_assert(offsetof(struct proto_queue_slab, leaf_count) == 8u, "slab leaves");
_Static_assert(offsetof(struct proto_queue_slab, worker_count) == 12u, "slab workers");

static inline int proto_queue_slab_init(struct proto_queue_slab *slab)
{
	pthread_mutexattr_t mattr;
	pthread_condattr_t cattr;
	uint32_t i;
	uint32_t wakes = 0;
	uint32_t leaves = 0;
	int rc = -1;

	if (slab == NULL)
		return -1;
	memset(slab, 0, sizeof *slab);
	slab->magic = PROTO_QUEUE_SLAB_MAGIC;
	slab->version = (uint16_t)PROTO_QUEUE_SLAB_VERSION;
	slab->leaf_count = PROTO_SCAFFOLD_LEAVES;
	slab->worker_count = PROTO_SCAFFOLD_WORKERS;
	if (pthread_mutexattr_init(&mattr) != 0)
		return -1;
	if (pthread_mutexattr_setpshared(&mattr, PTHREAD_PROCESS_SHARED) != 0)
		goto mattr;
	if (pthread_condattr_init(&cattr) != 0)
		goto mattr;
	if (pthread_condattr_setpshared(&cattr, PTHREAD_PROCESS_SHARED) != 0)
		goto cattr;
	for (i = 0; i < PROTO_SCAFFOLD_WORKERS; i++) {
		if (pthread_mutex_init(&slab->wake[i].mu, &mattr) != 0)
			goto fail;
		if (pthread_cond_init(&slab->wake[i].cv, &cattr) != 0) {
			pthread_mutex_destroy(&slab->wake[i].mu);
			goto fail;
		}
		wakes++;
	}
	for (i = 0; i < PROTO_SCAFFOLD_LEAVES; i++) {
		struct proto_action_queue *q = &slab->leaf[i].queue;

		if (pthread_mutex_init(&slab->leaf[i].mu, &mattr) != 0)
			goto fail;
		leaves++;
		q->magic = PROTO_QUEUE_MAGIC;
		q->version = (uint16_t)PROTO_LAYOUT_VERSION;
		q->capacity = PROTO_QUEUE_CAP;
	}
	rc = 0;
	goto cattr;
fail:
	while (leaves > 0) {
		leaves--;
		pthread_mutex_destroy(&slab->leaf[leaves].mu);
	}
	while (wakes > 0) {
		wakes--;
		pthread_cond_destroy(&slab->wake[wakes].cv);
		pthread_mutex_destroy(&slab->wake[wakes].mu);
	}
cattr:
	pthread_condattr_destroy(&cattr);
mattr:
	pthread_mutexattr_destroy(&mattr);
	return rc;
}

#endif
