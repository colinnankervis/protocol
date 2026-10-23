/* ruleset5. One 10 by 10 chunk. The simulation owns a sparse-set
 * of entities. This header declares the export. It is not a
 * ruleset body. The contract is rulesets/ruleset1.h.
 * docs/architecture/ruleset.md.
 *
 * load accepts a cells-only MAP5 file (version 5, reserved count
 * word, no objects after the cells) and a sibling OBJ5 file.
 * MAP1 and MAP2 are not accepted. apply is a thin adapter over
 * the entity components. legal_actions offers W, A, S, and D,
 * and offers HARVEST and DEPOSIT when that action would succeed
 * for the observer. The snapshot ruleset_id is 5. set_persist
 * records the game.conf flush switch. save writes the entity
 * set, including the account component, as OBJ5 bytes.
 */

#ifndef PROTOCOL_RULESET5_H
#define PROTOCOL_RULESET5_H

#include "rulesets/ruleset1.h"

const struct sim_ruleset *sim_ruleset5_export(void);

#endif
