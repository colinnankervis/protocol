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
void ruleset6_drop_duplicate(void *state, const struct proto_action *slot);
void ruleset6_take_scan(struct proto_scan_text *out);

#endif
