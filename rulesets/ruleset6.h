/* ruleset6. STR6 world, MAP6 cells, OBJ6 entities. This header
 * declares the export. It is not a ruleset body. The contract is
 * rulesets/ruleset_contract.h. docs/architecture/ruleset6.md.
 *
 * load accepts one STR6 file. Its cells section is MAP6 version 1.
 * Its entity section is OBJ6 version 1. Each entity is a
 * proto_obj6_entity prefix and PROTO_COMP_* records. world_gen
 * is copied from the cells header and is not
 * changed. A cell write stores the current sim_tick in that
 * cell's watermark. The published image is the whole world.
 * Communication extracts the 9 by 9. The snapshot ruleset_id is 6.
 */

#ifndef PROTOCOL_RULESET6_H
#define PROTOCOL_RULESET6_H

#include "rulesets/ruleset_contract.h"
#include "view/view.h"

#define RULESET6_KIND_DEER 51u
#define RULESET6_KIND_MEAT 11u
#define RULESET6_KIND_HALL 20u
#define RULESET6_KIND_BAG 22u
#define RULESET6_KIND_PLAYER 30u
#define RULESET6_KIND_DEAD_PLAYER 31u
#define RULESET6_KIND_UNIT 40u
#define RULESET6_KIND_DEAD_UNIT 41u
#define RULESET6_KIND_DEER_LIVE 50u

const struct sim_ruleset *sim_ruleset6_export(void);

/* Centered 9 by 9 from a published MAP6 image. cells has
 * PROTO_VIEW6_CELLS entries, row-major, local (0,0) first.
 * Outside the map is terrain_id 0 and watermark 0. publisher
 * is left 0. world_gen is copied from the image.
 */
int ruleset6_extract_viewport(const void *image, int32_t cx, int32_t cy,
			      struct proto_view6_window *win,
			      struct proto_map6_cell *cells);

void ruleset6_note_enter(const struct proto_enter *enter);
void ruleset6_apply_capability(void *state, const struct proto_action *slot,
			       const uint8_t *bytes, uint32_t nbytes);

/* 0 when this packet is a harvest or deposit that would be applied.
 * *out is that verb, including the resume token. Nothing is recorded.
 * 1 leaves the packet for apply_capability.
 */
int ruleset6_capability_verb(void *state, const struct proto_action *slot,
			     const uint8_t *bytes, uint32_t nbytes,
			     struct proto_action *out);

/* 0 is a current move-to. *target is that object. Nothing is recorded.
 * 1 is not a move-to. 2 is a move-to whose refusal is already recorded.
 */
int ruleset6_capability_move(void *state, const struct proto_action *slot,
			     const uint8_t *bytes, uint32_t nbytes, uint64_t *target);

/* Records code for a move-to. The action id stays the slot's. The
 * token is copied from the capability text.
 */
void ruleset6_capability_finish(void *state, const struct proto_action *slot,
				const uint8_t *bytes, uint32_t nbytes, uint16_t code);

/* Fills one cardinal from a move-to. No record. 0 on success. */
int ruleset6_capability_cardinal(const struct proto_action *slot, const uint8_t *bytes,
				 uint32_t nbytes, uint16_t action, struct proto_action *out);

/* 1 when local (x, y) can be entered. mover 0, or an id that is not
 * on this leaf, does not keep its own cell open.
 */
int ruleset6_enterable(void *state, uint64_t mover, int32_t x, int32_t y);

void ruleset6_drop_duplicate(void *state, const struct proto_action *slot);
void ruleset6_take_scan(struct proto_scan_text *out);

/* Point this thread at the world that published `state`. apply and
 * save do this themselves. note_enter, take_scan, request_full, and
 * clock read the binding, so a caller invokes ruleset6_use first.
 * `state` is the published MAP6 image returned by load.
 */
void ruleset6_use(void *state);

/* Same as load, from an STR6 buffer. The caller keeps `bytes`. */
int ruleset6_load_mem(const unsigned char *bytes, size_t nbytes,
		      void **state, uint64_t *image_bytes);

/* One entity with no children of its own. A crossing does not carry
 * this struct. The slot carries a ruleset6_body.
 */
struct ruleset6_item {
	uint64_t object_id;
	uint32_t kind;
	int32_t qty;
	int32_t cap;
	uint16_t name_len;
	uint16_t reserved;
	char name[32];
};

/* One entity in a carried closure. child[] indexes ruleset6_body.node.
 * A pack holds eight ids. The root of the closure is not a node.
 */
struct ruleset6_node {
	uint64_t object_id;
	uint64_t account;
	uint64_t actor_id;
	uint32_t kind;
	uint32_t caste_id;
	int32_t qty;
	int32_t cap;
	uint8_t gm;
	uint8_t health;
	uint8_t thirst;
	uint8_t hunger;
	uint8_t ident_kind;
	uint8_t ident_singleton;
	uint8_t has_inv;
	uint8_t has_qty;
	uint8_t has_cap;
	uint8_t reserved0;
	uint16_t name_len;
	uint16_t caste_len;
	char name[32];
	char caste[32];
	uint32_t child_n;
	uint32_t child[8];
	uint64_t agent_version;
};

/* The positioned body, or the entity a neighbor verb moves, and every
 * entity reachable from its pack. A repeated id stays with the first
 * parent. node is heap storage for this copy only. Attach, cell apply,
 * and entity finish do not free it. The owner calls ruleset6_body_release
 * once the record has been applied or restored. A cell is given only
 * where that verb places the root.
 */
struct ruleset6_body {
	uint64_t object_id;
	uint64_t account;
	uint64_t actor_id;
	uint32_t kind;
	uint32_t caste_id;
	uint8_t gm;
	uint8_t health;
	uint8_t thirst;
	uint8_t hunger;
	uint8_t ident_kind;
	uint8_t ident_singleton;
	uint8_t has_inv; /* ECS_INV was set, including an empty pack */
	uint8_t has_qty;
	uint8_t has_cap;
	uint8_t reserved0;
	uint16_t name_len;
	uint16_t caste_len;
	char name[32];
	char caste[32];
	int32_t qty;
	int32_t cap;
	uint32_t inv_n;
	uint32_t child[8];
	uint64_t agent_version; /* counter at detach; attach writes this value */
	uint32_t node_n;
	struct ruleset6_node *node;
};

int ruleset6_detach(void *state, uint64_t object_id, struct ruleset6_body *out);
int ruleset6_attach(void *state, const struct ruleset6_body *in, int32_t x, int32_t y);
/* One past the copied counter for a player or a unit. */
uint64_t ruleset6_cross_post(const struct ruleset6_body *body);
/* Drops the crossing stamp detach remembered. */
void ruleset6_cross_clear(void *state);
/* Frees the closure pool and clears the pointer. NULL is safe. */
void ruleset6_body_release(struct ruleset6_body *body);

/* Cross-leaf cell commands. The source checks the actor and, for a
 * drop, removes the carried closure. The destination applies the local
 * cell. cell_apply returns -1 when a drop was not placed. cell_restore
 * puts that closure back. cell_deny records NOT_AFFORDED. Create,
 * spawn-unit, kick, death, scan, and terrain pass a null body.
 */
int ruleset6_cell_auth(void *state, const struct proto_action *slot, int in_range,
		       struct ruleset6_body *item);
int ruleset6_cell_apply(void *state, const struct proto_action *slot,
			const struct ruleset6_body *item);
int ruleset6_cell_restore(void *state, uint64_t actor_id, const struct ruleset6_body *item);
void ruleset6_cell_deny(void *state, const struct proto_action *slot);

/* Cross-leaf entity commands. entity_at returns the local cell of a
 * positioned id, or of its positioned holder. entity_auth checks the
 * actor on the source and, for deposit, removes the carried closure.
 * entity_apply mutates the destination and does not record a result.
 * entity_finish records OK on the actor's leaf and, except for
 * deposit, puts the closure into that pack. entity_restore undoes the
 * side that succeeded. Deposit returns 1 when the closure was removed
 * here and the actor is on another leaf. entity_deny records the
 * code on the actor. entity_reap destroys a corpse at quantity 0.
 */
int ruleset6_entity_at(void *state, uint64_t object_id, int32_t *x, int32_t *y,
		       uint32_t *kind, uint64_t *holder);
int ruleset6_entity_auth(void *state, const struct proto_action *slot, int in_range,
			 struct ruleset6_body *item);
int ruleset6_entity_apply(void *state, const struct proto_action *slot,
			  struct ruleset6_body *item, int32_t *cell_x, int32_t *cell_y,
			  int32_t *undo_qty, uint64_t *holder, uint16_t *code);
int ruleset6_entity_finish(void *state, const struct proto_action *slot,
			   const struct ruleset6_body *item);
int ruleset6_entity_restore(void *state, const struct proto_action *slot,
			    const struct ruleset6_body *item, int32_t cell_x, int32_t cell_y,
			    int32_t undo_qty, uint64_t holder);
void ruleset6_entity_deny(void *state, const struct proto_action *slot, uint16_t code);
void ruleset6_entity_reap(void *state, const struct proto_action *slot);

/* Every live object id on this world, including a carried item.
 * A cap shorter than the live set returns -1 and writes nothing.
 */
int ruleset6_entity_ids(void *state, uint64_t *ids, uint32_t cap, uint32_t *n);

/* Actors on the four rims. count[0] is north (y == side - 1),
 * count[1] east (x == side - 1), count[2] south (y == 0),
 * count[3] west (x == 0). A corner counts on both rims.
 * A body with no position is not counted.
 */
void ruleset6_face_actors(void *state, uint32_t count[4]);

#endif
