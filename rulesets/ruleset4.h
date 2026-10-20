/* ruleset4. The 10 by 10 grid with persistence. The advertised
 * actions are W, A, S, and D. This header declares the export.
 * It is not a ruleset body. The contract is rulesets/ruleset1.h.
 * docs/architecture/ruleset.md.
 *
 * load accepts a cells-only MAP2 file (version 2, reserved count
 * word, no objects after the cells) and a sibling OBJ1 file.
 * MAP1 is not accepted. apply implements ENTER,
 * LEAVE, and move. LEAVE sets the offline flag and does not remove
 * the object. ENTER clears that flag and leaves a saved (x, y)
 * untouched, or appends a new object at (0, 0). legal_actions
 * offers W, A, S, and D (ids 5, 6, 7, and 8). The snapshot
 * ruleset_id is 4.
 */

#ifndef PROTOCOL_RULESET4_H
#define PROTOCOL_RULESET4_H

#include "rulesets/ruleset1.h"

const struct sim_ruleset *sim_ruleset4_export(void);

#endif
