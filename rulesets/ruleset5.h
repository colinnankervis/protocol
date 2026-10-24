/* ruleset5. One 10 by 10 chunk. The simulation owns a sparse-set
 * of entities. This header declares the export. It is not a
 * ruleset body. The contract is rulesets/ruleset_contract.h.
 * docs/architecture/ruleset.md.
 *
 * load accepts a cells-only MAP5 file (version 5, reserved count
 * word, no objects after the cells) and a sibling OBJ5 file.
 * MAP1 and MAP2 are not accepted. apply is a thin adapter over
 * the entity components. legal_actions offers W, A, S, and D
 * when the destination cell looks enterable, and offers HARVEST
 * when that entity is within Chebyshev distance 1 and the action
 * would succeed. It offers DEPOSIT when exactly one hall is in
 * that range and a carried item would be accepted. The snapshot
 * ruleset_id is 5. A ruleset5 snapshot appends that account's
 * cargo section after the affordance sets.
 * set_persist records the game.conf flush switch: 0 off, 1 objects,
 * 2 on.
 * save writes the entity set, including the account component,
 * as OBJ5 bytes. save_map writes the MAP5 cells when mode is 2
 * and a cell has changed.
 */

#ifndef PROTOCOL_RULESET5_H
#define PROTOCOL_RULESET5_H

#include "rulesets/ruleset_contract.h"

const struct sim_ruleset *sim_ruleset5_export(void);

#endif
