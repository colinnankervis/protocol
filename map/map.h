/* Map chunk. The live cache image in the memfd that communication
 * copies is one concatenated image: this header, then the cells,
 * then the objects. The disk file is one STR5 store at the map
 * path. Section 1 is a MAP5 cells image. Section 2 is an OBJ5
 * entity image. The ruleset projects the live image from that set.
 *
 * PROTO_MAP_MAGIC is MAP1. PROTO_MAP2_MAGIC is MAP2. ruleset5
 * does not accept either file. PROTO_MAP_CELL_V1_SIZE is the
 * 12-byte cell those older files stored. proto_map_cell carries
 * a flags word. PROTO_OBJ_MAGIC (OBJ1) is the older object file.
 *
 * PROTO_MAP5_MAGIC is MAP5, the cells section inside the store.
 * Its version field is PROTO_MAP5_VERSION (6). The header is 32
 * bytes. The cell record is proto_map5_cell: x, y, terrain_id,
 * flags. terrain_id 1 is water and 5 is mountain. The word after
 * cell_count is reserved and zero in that section. No object
 * array follows the cells.
 * PROTO_OBJ5_MAGIC (OBJ5), version PROTO_OBJ5_VERSION (5), is the
 * entity section: a proto_obj5_chunk, then entity_count variable
 * entity records. The live cache is one concatenated image, magic MAP5.
 * It reuses the reserved word as the live count of objects that
 * have a position. A fixed trailer after the reserved object
 * slots carries sim_tick, the name and component summary, that
 * tick's result records, and the affordance block.
 *
 * The simulation is the only writer of cells and objects. The
 * communication daemon reads the cache. It copies one image when
 * the map seqlock is even and unchanged across the copy. The copy
 * starts at the published front_offset. It does not take the chunk
 * lock to build a view.
 *
 * The memfd holds three copies of that image (Front, Back, Flush).
 * The published nbytes is one copy. front_offset selects it.
 * game.conf flush=off writes nothing. flush=on writes one STR5
 * file at the map path: a section directory, then the MAP5 cells
 * and the OBJ5 entities. The write is path.tmp, an fsync, and a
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

#define PROTO_MAP_MAGIC PROTO_FOURCC('M', 'A', 'P', '1')

/* Older cells-only map. ruleset5 does not accept it. */
#define PROTO_MAP2_MAGIC PROTO_FOURCC('M', 'A', 'P', '2')

/* Older object file beside a MAP2 map. ruleset5 does not accept it. */
#define PROTO_OBJ_MAGIC PROTO_FOURCC('O', 'B', 'J', '1')

/* Object-file version. Independent of PROTO_LAYOUT_VERSION. */
#define PROTO_OBJ_VERSION 1u

/* Cells image inside an STR5 store. MAP1 and MAP2 are not accepted. */
#define PROTO_MAP5_MAGIC PROTO_FOURCC('M', 'A', 'P', '5')

/* Entity image inside an STR5 store. */
#define PROTO_OBJ5_MAGIC PROTO_FOURCC('O', 'B', 'J', '5')

/* ruleset5 file versions. Independent of PROTO_LAYOUT_VERSION and
 * of PROTO_MAP_VERSION.
 */
#define PROTO_MAP5_VERSION 6u
#define PROTO_OBJ5_VERSION 5u

/* One file for a map. Section 1 is a MAP5 cells image. Section 2
 * is an OBJ5 entity image. Section type 3 is reserved for a future
 * player record. This version does not write it.
 */
#define PROTO_STORE5_MAGIC PROTO_FOURCC('S', 'T', 'R', '5')
#define PROTO_STORE5_VERSION 1u
#define PROTO_STORE5_CELLS 1u
#define PROTO_STORE5_ENTITIES 2u

typedef struct proto_store5_hdr {
	uint32_t magic;
	uint16_t version;
	uint16_t section_count;
	uint32_t flags;
	uint32_t reserved;
} proto_store5_hdr;

typedef struct proto_store5_section {
	uint16_t type;
	uint16_t reserved0;
	uint32_t reserved1;
	uint64_t offset;
	uint64_t length;
} proto_store5_section;

/* Chunk version for an image whose cells carry flags. The shared
 * layout version in common.h stays 1.
 */
#define PROTO_MAP_VERSION 2u

/* terrain_id values on a MAP5 cell. Movement into water or
 * mountain is rejected. Coast, plains, and forest are walkable.
 */
#define PROTO_TERRAIN_WATER 1u
#define PROTO_TERRAIN_COAST 2u
#define PROTO_TERRAIN_PLAINS 3u
#define PROTO_TERRAIN_FOREST 4u
#define PROTO_TERRAIN_MOUNTAIN 5u

/* A version-1 cell is x, y, material_id and has no flags word. */
#define PROTO_MAP_CELL_V1_SIZE 12u

/* A player object's id is this base plus the account id. Objects
 * stored in a map file use ids below the base, so a player cannot
 * take over a scenery object.
 */
#define PROTO_PLAYER_OBJECT_BASE (1ull << 32)

enum proto_map_flags {
	PROTO_MAP_DIRTY = 1u << 0,
	PROTO_MAP_PAUSED = 1u << 1, /* ruleset5 cache header; not stored */
	PROTO_MAP_PAUSE_GM = 1u << 2 /* pause switch is gm; cache header; not stored */
};

/* 32 bytes. generation is at offset 8. The word after cell_count
 * is the live object count in the cache and zero in a cells section.
 */
typedef struct proto_map_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint64_t generation;
	uint32_t flags;
	uint32_t cell_count;
	/* MAP1: how many proto_map_object records follow the cells.
	 * MAP2 on disk: reserved, and the value is zero. The live
	 * MAP5 cache reuses object_count as the positioned-object count.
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
 * flags bit 0 is PROTO_OBJECT_TAKES_ONE. A hall sets it when the
 * hall will take one more quantity-1 item. Other objects leave it 0.
 */
enum proto_object_flags {
	PROTO_OBJECT_TAKES_ONE = 1u
};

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

/* OBJ1 object file. object_count proto_map_object records follow.
 * generation is this file's own counter.
 */
typedef struct proto_object_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t object_count;
	uint32_t generation;
	uint32_t reserved1;
	uint32_t reserved2;
} proto_object_chunk;

_Static_assert(sizeof(struct proto_map_chunk) == 32u, "map chunk header");
_Static_assert(sizeof(struct proto_map_cell) == 16u, "map cell");
_Static_assert(PROTO_MAP_CELL_V1_SIZE == 12u, "version-1 cell");
_Static_assert(sizeof(struct proto_map_object) == 40u, "map object");
_Static_assert(offsetof(struct proto_map_object, agent_mark) == 24u, "agent mark");
_Static_assert(offsetof(struct proto_map_object, caste_id) == 28u, "object caste");
_Static_assert(offsetof(struct proto_map_object, actor_id) == 32u, "object actor");
_Static_assert(sizeof(struct proto_object_chunk) == 24u, "object chunk");
_Static_assert(offsetof(struct proto_map_cell, flags) == 12u, "cell flags");
_Static_assert(offsetof(struct proto_map_object, flags) == 20u, "object flags");
_Static_assert(offsetof(struct proto_map_chunk, generation) == 8u, "generation");
_Static_assert(offsetof(struct proto_map_chunk, cell_count) == 20u, "cell count");
_Static_assert(offsetof(struct proto_map_chunk, object_count) == 24u, "count word");
_Static_assert(offsetof(struct proto_object_chunk, object_count) == 8u, "obj count");
_Static_assert(offsetof(struct proto_object_chunk, generation) == 12u, "obj generation");
_Static_assert(PROTO_MAP2_MAGIC != PROTO_MAP_MAGIC, "MAP2 is not MAP1");
_Static_assert(PROTO_OBJ_MAGIC != PROTO_MAP_MAGIC, "OBJ1 is not MAP1");
_Static_assert(PROTO_OBJ_MAGIC != PROTO_MAP2_MAGIC, "OBJ1 is not MAP2");

/* MAP5 chunk. Same 32-byte shape as proto_map_chunk. In the cells
 * section the word after cell_count is zero and no objects follow.
 * The ruleset5 cache reuses object_count as the number of
 * positioned objects packed at the start of the object slots.
 */
typedef struct proto_map5_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint64_t generation;
	uint32_t flags;
	uint32_t cell_count;
	union {
		uint32_t object_count;
		uint32_t objects_reserved;
	};
} proto_map5_chunk;

/* MAP5 cell. Same width as proto_map_cell. terrain_id replaces
 * material_id at the same offset. Values are 1..5.
 */
typedef struct proto_map5_cell {
	int32_t x;
	int32_t y;
	uint32_t terrain_id;
	uint32_t flags;
} proto_map5_cell;

/* OBJ5 entity image. entity_count entity records follow this header.
 * generation is this section's own counter and is a uint32.
 * reserved0, reserved1, and reserved2 are zero in a written file.
 */
typedef struct proto_obj5_chunk {
	uint32_t magic;
	uint16_t version;
	uint16_t reserved0;
	uint32_t entity_count;
	uint32_t generation;
	uint32_t reserved1;
	uint32_t reserved2;
} proto_obj5_chunk;

/* One OBJ5 entity prefix. comp_count components follow on disk
 * with no gap. reserved is 0. The on-disk prefix is
 * PROTO_OBJ5_ENTITY_BYTES (12). This struct has a uint64, so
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
 *   len does not include the pad. len is at most PROTO_MAP5_NAME_MAX.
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
 *   family_id stays 0. OBJ5 stores this record. kind is
 *   proto_identity_kind. A unit is PROTO_IDENTITY_AGENT. Absent
 *   on deer, halls, items, terrain, and a corpse.
 */
#define PROTO_MAP5_NAME_MAX 32u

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
	uint64_t family_id; /* stays 0. OBJ5 stores this 56-byte record. */
	uint64_t actor_id;
	char caste[32];
} proto_comp_identity;

_Static_assert(sizeof(struct proto_comp_vitals) == 4u, "vitals");
_Static_assert(sizeof(struct proto_comp_identity) == 56u, "identity");
_Static_assert(offsetof(struct proto_comp_identity, caste_id) == 4u, "identity caste");
_Static_assert(offsetof(struct proto_comp_identity, family_id) == 8u, "identity family");

#define PROTO_OBJ5_ENTITY_BYTES 12u

typedef struct proto_obj5_entity {
	uint64_t object_id;
	uint16_t comp_count;
	uint16_t reserved;
} proto_obj5_entity;

typedef struct proto_comp_hdr {
	uint16_t type;
	uint16_t size;
} proto_comp_hdr;

/* Reserved object slots in the ruleset5 cache, including live
 * positioned objects. The trailer starts after this many
 * proto_map_object records, not after object_count.
 */
#define PROTO_MAP5_OBJECT_CAP 256u

/* Result records kept for one published tick. */
#define PROTO_MAP5_RESULT_CAP 256u

/* Cache trailer header. proto_map5_pub[PROTO_MAP5_OBJECT_CAP]
 * follows, then proto_map5_result[PROTO_MAP5_RESULT_CAP], then
 * one proto_map5_affords block, then one proto_map5_cargos
 * block. pub_count and result_count are the live prefixes. A
 * pub record is a positioned entity. quantity or capacity is
 * INT32_MIN when that component is absent. account_id is 0
 * when the entity is not a player. Contained items have no
 * position and are absent here and from the object array.
 *
 * The affordance block is a derived cache, not world state. It
 * is not written to the MAP5 or OBJ5 file. actor_id is the
 * player account or the unit actor id (PROTO_UNIT_ACTOR_BASE
 * plus the object id). A target with entity_id 0 is the cell (x, y).
 * Harvest sets entity_id and that entity's cell. Deposit sets
 * entity_id to the carried item and x, y to the hall cell.
 * Range for those two is Chebyshev distance at most 1.
 * Spare slots stay zero. actor_count and action_count are the
 * live prefixes. The memfd copy is unfiltered. The wire copy
 * omits another actor's DEPOSIT action. TRACE_MODE and
 * TRACE_TARGET are omitted the same way.
 *
 * The cargo block follows the affordance block. It is derived
 * cache, not part of the MAP5 or OBJ5 file. A pack's account_id
 * is the actor id. For a player that id is the account. A unit
 * pack uses the unit actor id and appears once that body has
 * held an item. A hall has no pack. Items in a pack are contained
 * entities and are absent from the object array and from proto_map5_pub.
 *
 * proto_map5_publish follows the cargo block. It is derived
 * cache, not part of the STR5 file. kind 0 is a full snapshot.
 * kind 1 is a delta. Communication copies ops onto
 * PROTO_VIEW_DELTA and does not read the codes.
 */
#define PROTO_MAP5_AFFORD_ACTORS 128u
#define PROTO_MAP5_AFFORD_ACTIONS 16u
#define PROTO_MAP5_AFFORD_TARGETS 8u
typedef struct proto_map5_tail {
	uint64_t sim_tick;
	uint32_t pub_count;
	uint32_t result_count;
	uint64_t world_version; /* not generation, not sim_tick */
} proto_map5_tail;

typedef struct proto_map5_pub {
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
	char name[PROTO_MAP5_NAME_MAX];
	uint64_t agent_version; /* player or unit counter, else 0 */
} proto_map5_pub;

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
typedef struct proto_map5_result {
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
} proto_map5_result;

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

typedef struct proto_map5_afford_action {
	uint16_t action_id;
	uint16_t target_count;
	uint32_t reserved;
	struct proto_afford_target targets[PROTO_MAP5_AFFORD_TARGETS];
} proto_map5_afford_action;

typedef struct proto_map5_afford_actor {
	uint64_t actor_id;
	uint16_t action_count;
	uint16_t reserved0;
	uint32_t reserved1;
	struct proto_map5_afford_action actions[PROTO_MAP5_AFFORD_ACTIONS];
} proto_map5_afford_actor;

typedef struct proto_map5_affords {
	uint32_t actor_count;
	uint32_t reserved;
	struct proto_map5_afford_actor actors[PROTO_MAP5_AFFORD_ACTORS];
} proto_map5_affords;

/* ECS_INV_CAP. Not a new cap. */
#define PROTO_MAP5_CARGO_CAP 8u
/* Cap on packs. A player always has one. A unit has one after it has held an item. */
#define PROTO_MAP5_CARGO_PACKS 128u

typedef struct proto_map5_cargo_item {
	uint64_t object_id;
	uint32_t designation_id;
	int32_t quantity;
	uint16_t name_len;
	uint16_t reserved; /* 0 */
	char name[PROTO_MAP5_NAME_MAX]; /* 32 bytes, offset 20 */
} proto_map5_cargo_item;

typedef struct proto_map5_cargo_pack {
	uint64_t account_id;
	uint32_t count;
	uint32_t cap; /* always PROTO_MAP5_CARGO_CAP */
	struct proto_map5_cargo_item items[PROTO_MAP5_CARGO_CAP];
} proto_map5_cargo_pack;

typedef struct proto_map5_cargos {
	uint32_t pack_count;
	uint32_t reserved; /* 0 */
	struct proto_map5_cargo_pack packs[PROTO_MAP5_CARGO_PACKS];
} proto_map5_cargos;

/* Cache record after the cargo block. Not part of the STR5 file.
 * FULL means the next wire view is a snapshot. DELTA means the
 * ops are the body of PROTO_VIEW_DELTA. op_bytes is the live
 * prefix of ops. agent_version on the wire is filled per observer.
 */
#define PROTO_PUBLISH_FULL 0u
#define PROTO_PUBLISH_DELTA 1u
#define PROTO_DELTA_MAX 8192u

typedef struct proto_map5_publish {
	uint32_t kind;
	uint32_t op_count;
	uint64_t base_world_version;
	uint64_t world_version;
	uint32_t op_bytes;
	uint32_t reserved; /* 0 */
	uint8_t ops[PROTO_DELTA_MAX];
} proto_map5_publish;

/* Bytes of one ruleset5 cache image. cell_count is the live
 * cell count. Object slots, results, the affordance block, the
 * cargo block, and the publish block are fixed, so the
 * triple-buffer stride does not change when a predicate is added.
 */
static inline size_t proto_map5_image_bytes(uint32_t cell_count)
{
	return sizeof(struct proto_map5_chunk) +
	       (size_t)cell_count * sizeof(struct proto_map5_cell) +
	       (size_t)PROTO_MAP5_OBJECT_CAP * sizeof(struct proto_map_object) +
	       sizeof(struct proto_map5_tail) +
	       (size_t)PROTO_MAP5_OBJECT_CAP * sizeof(struct proto_map5_pub) +
	       (size_t)PROTO_MAP5_RESULT_CAP * sizeof(struct proto_map5_result) +
	       sizeof(struct proto_map5_affords) +
	       sizeof(struct proto_map5_cargos) +
	       sizeof(struct proto_map5_publish);
}

_Static_assert(sizeof(struct proto_map5_chunk) == 32u, "map5 chunk");
_Static_assert(offsetof(struct proto_map5_chunk, generation) == 8u, "map5 generation");
_Static_assert(offsetof(struct proto_map5_chunk, cell_count) == 20u, "map5 cells");
_Static_assert(offsetof(struct proto_map5_chunk, object_count) == 24u, "map5 count");
_Static_assert(sizeof(struct proto_map5_chunk) == sizeof(struct proto_map_chunk),
	       "map5 matches map chunk");
_Static_assert(sizeof(struct proto_map5_cell) == 16u, "map5 cell");
_Static_assert(offsetof(struct proto_map5_cell, terrain_id) == 8u, "terrain");
_Static_assert(offsetof(struct proto_map5_cell, flags) == 12u, "map5 flags");
_Static_assert(sizeof(struct proto_obj5_chunk) == 24u, "obj5 chunk");
_Static_assert(offsetof(struct proto_obj5_chunk, entity_count) == 8u, "entities");
_Static_assert(offsetof(struct proto_obj5_chunk, generation) == 12u, "obj5 gen");
_Static_assert(offsetof(struct proto_obj5_entity, comp_count) == 8u, "comp count");
_Static_assert(offsetof(struct proto_obj5_entity, reserved) == 10u, "entity reserved");
_Static_assert(PROTO_OBJ5_ENTITY_BYTES == 12u, "on-disk entity prefix");
_Static_assert(sizeof(struct proto_comp_hdr) == 4u, "component header");
_Static_assert(sizeof(struct proto_map5_tail) == 24u, "map5 tail");
_Static_assert(offsetof(struct proto_map5_tail, world_version) == 16u, "map5 world");
_Static_assert(sizeof(struct proto_map5_pub) == 88u, "map5 pub");
_Static_assert(offsetof(struct proto_map5_pub, name) == 48u, "pub name");
_Static_assert(offsetof(struct proto_map5_pub, agent_version) == 80u, "pub agent");
_Static_assert(sizeof(struct proto_map5_result) == 120u, "map5 result");
_Static_assert(offsetof(struct proto_map5_result, resume_token) == 40u,
	       "map5 result token");
_Static_assert(offsetof(struct proto_map5_result, world_version) == 104u,
	       "map5 result world");
_Static_assert(offsetof(struct proto_map5_result, agent_version) == 112u,
	       "map5 result agent");
_Static_assert(sizeof(struct proto_afford_target) == 16u, "afford target");
_Static_assert(sizeof(struct proto_map5_afford_action) == 136u, "afford action");
_Static_assert(sizeof(struct proto_map5_afford_actor) == 2192u, "afford actor");
_Static_assert(sizeof(struct proto_map5_affords) == 280584u, "afford block");
_Static_assert(PROTO_MAP5_AFFORD_ACTORS == 128u, "afford actors");
_Static_assert(sizeof(struct proto_store5_hdr) == 16u, "store header");
_Static_assert(sizeof(struct proto_store5_section) == 24u, "store section");
_Static_assert(PROTO_STORE5_MAGIC != PROTO_MAP5_MAGIC, "STR5 is not MAP5");
_Static_assert(PROTO_STORE5_MAGIC != PROTO_OBJ5_MAGIC, "STR5 is not OBJ5");
_Static_assert(sizeof(struct proto_map5_cargo_item) == 56u, "cargo item");
_Static_assert(offsetof(struct proto_map5_cargo_item, name) == 20u, "cargo name");
_Static_assert(sizeof(struct proto_map5_cargo_pack) == 464u, "cargo pack");
_Static_assert(offsetof(struct proto_map5_cargo_pack, items) == 16u, "cargo items");
_Static_assert(sizeof(struct proto_map5_cargos) == 59400u, "cargo block");
_Static_assert(offsetof(struct proto_map5_cargos, packs) == 8u, "cargo packs");
_Static_assert(sizeof(struct proto_map5_publish) == 8224u, "publish block");
_Static_assert(offsetof(struct proto_map5_publish, base_world_version) == 8u,
	       "publish base");
_Static_assert(offsetof(struct proto_map5_publish, ops) == 32u, "publish ops");
_Static_assert(PROTO_MAP5_CARGO_CAP == 8u, "cargo cap");
_Static_assert(PROTO_MAP5_CARGO_PACKS == 128u, "cargo packs cap");
_Static_assert(PROTO_MAP5_MAGIC != PROTO_MAP_MAGIC, "MAP5 is not MAP1");
_Static_assert(PROTO_MAP5_MAGIC != PROTO_MAP2_MAGIC, "MAP5 is not MAP2");
_Static_assert(PROTO_OBJ5_MAGIC != PROTO_OBJ_MAGIC, "OBJ5 is not OBJ1");
_Static_assert(PROTO_OBJ5_MAGIC != PROTO_MAP5_MAGIC, "OBJ5 is not MAP5");
_Static_assert(PROTO_MAP5_OBJECT_CAP == 256u, "map5 object slots");

/* STR6 store. Section 1 is a MAP6 cells image. Section 2 is an
 * OBJ6 entity image. The directory matches STR5. Ruleset 5 does
 * not accept this magic.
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

/* Same 24-byte header as OBJ5. Entity prefixes and component
 * layouts are the OBJ5 records. The magic and version differ.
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

/* Live ruleset6 cache. Header and cells differ from MAP5. The
 * object slots and the trailer (tail, pubs, results, affords,
 * cargos, publish) are the ruleset5 records.
 */
static inline size_t proto_map6_image_bytes(uint32_t cell_count)
{
	return sizeof(struct proto_map6_chunk) +
	       (size_t)cell_count * sizeof(struct proto_map6_cell) +
	       (size_t)PROTO_MAP5_OBJECT_CAP * sizeof(struct proto_map_object) +
	       sizeof(struct proto_map5_tail) +
	       (size_t)PROTO_MAP5_OBJECT_CAP * sizeof(struct proto_map5_pub) +
	       (size_t)PROTO_MAP5_RESULT_CAP * sizeof(struct proto_map5_result) +
	       sizeof(struct proto_map5_affords) +
	       sizeof(struct proto_map5_cargos) +
	       sizeof(struct proto_map5_publish);
}

_Static_assert(sizeof(struct proto_store6_hdr) == 16u, "store6 header");
_Static_assert(sizeof(struct proto_store6_section) == 24u, "store6 section");
_Static_assert(sizeof(struct proto_store6_hdr) == sizeof(struct proto_store5_hdr),
	       "store directory");
_Static_assert(sizeof(struct proto_store6_section) == sizeof(struct proto_store5_section),
	       "store section");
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
_Static_assert(sizeof(struct proto_obj6_chunk) == sizeof(struct proto_obj5_chunk),
	       "obj6 matches obj5");
_Static_assert(PROTO_MAP6_CELL_CAP == 40000u, "map6 cell cap");
_Static_assert(PROTO_STORE6_MAGIC != PROTO_STORE5_MAGIC, "STR6 is not STR5");
_Static_assert(PROTO_MAP6_MAGIC != PROTO_MAP5_MAGIC, "MAP6 is not MAP5");
_Static_assert(PROTO_OBJ6_MAGIC != PROTO_OBJ5_MAGIC, "OBJ6 is not OBJ5");

#endif
