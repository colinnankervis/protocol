/* ruleset5. One 10 by 10 chunk. The simulation owns a sparse-set
 * of entities. This header declares the export. It is not a
 * ruleset body. The contract is rulesets/ruleset_contract.h.
 * docs/architecture/ruleset.md.
 *
 * load accepts one STR5 file at the map path. Its cells section
 * is MAP5 (version 6, reserved count word, no objects after the
 * cells) and its entity section is OBJ5. Any other magic fails.
 * MAP1 and MAP2 are not accepted. apply is a thin adapter over
 * the entity components.
 * legal_actions offers W, A, S, and D when the destination cell
 * looks enterable, and offers HARVEST when that entity is within
 * Chebyshev distance 1 and the action would succeed. It offers
 * DEPOSIT when exactly one hall is in that range and a carried
 * item would be accepted. A game master, marked at ENTER from
 * the login kind and not stored in the file, is also offered
 * KICK, DESTROY, SCAN, CREATE, and MODIFY_TERRAIN. PICKUP and
 * DROP are offered to every player who has a ground item or a
 * carried item in range. PAUSE and UNPAUSE are offered when the
 * pause switch allows that player. The cache header sets
 * PROTO_MAP_PAUSE_GM while that switch is game master. That bit
 * is not stored. A paused tick offers unpause and still offers
 * KICK, DESTROY, SCAN, CREATE, and MODIFY_TERRAIN to a game
 * master. While simulation_trace is on it also offers TRACE_MODE
 * and TRACE_TARGET. It withholds the other player commands.
 * Those edits and the two trace commands still apply while the
 * tick is paused. SCAN and the trace commands do not change the
 * map. The readout is ruleset5_take_scan.
 * The snapshot ruleset_id is 5. A ruleset5 snapshot appends that
 * account's cargo section after the affordance sets.
 * set_persist bit 0 is the game.conf flush switch. Bits 1 and 2
 * are the pause switch: 0 off, 1 any player, 2 game master.
 * save writes one STR5 file. The cells section is MAP5. The
 * entity section is OBJ5, including the account component and
 * an empty player inventory.
 */

#ifndef PROTOCOL_RULESET5_H
#define PROTOCOL_RULESET5_H

#include "rulesets/ruleset_contract.h"
#include "view/view.h"

/* Designations this ruleset publishes. Deer, meat, hall, player, and
 * the first caste-unit body. 12 is an unnamed hide in fixtures.
 */
#define RULESET5_KIND_DEER 10u
#define RULESET5_KIND_MEAT 11u
#define RULESET5_KIND_HALL 20u
#define RULESET5_KIND_PLAYER 30u
#define RULESET5_KIND_UNIT 40u

const struct sim_ruleset *sim_ruleset5_export(void);

/* The world thread copies the session enter annex here before
 * apply of ENTER. A null pointer clears it. The ruleset reads
 * that copy when the new body is created and then clears it.
 */
void ruleset5_note_enter(const struct proto_enter *enter);

/* Parse one capability-request annex and apply move-to, harvest,
 * or deposit. bytes are the annex copy. The marker slot is not
 * applied as an action. Does not eval.
 */
void ruleset5_apply_capability(void *state, const struct proto_action *slot,
			       const uint8_t *bytes, uint32_t nbytes);

/* The ring already applied this actor in the current drain. Record
 * a rejection and do not run the action.
 */
void ruleset5_drop_duplicate(void *state, const struct proto_action *slot);

/* Copies the readout from the latest SCAN apply and clears it.
 * A refused scan has nbytes 0 and that command's seq. A null
 * pointer leaves the buffer alone.
 */
void ruleset5_take_scan(struct proto_scan_text *out);

#endif
