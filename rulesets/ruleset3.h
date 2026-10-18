/* ruleset3. A 10 by 10 grid. The advertised actions are W, A, S,
 * and D: up, left, down, and right. This header declares the
 * export. It is not a ruleset body. The contract is
 * rulesets/ruleset1.h. docs/architecture/ruleset.md.
 */

#ifndef PROTOCOL_RULESET3_H
#define PROTOCOL_RULESET3_H

#include "rulesets/ruleset1.h"

const struct sim_ruleset *sim_ruleset3_export(void);

#endif
