/* Ruleset contract. The simulation daemon is the mechanism.
 * A ruleset is the policy: the map, the physics, time, and
 * the affordances. Private state stays behind the void pointer.
 * Registration is the ruleset's export. There is no constructor
 * and no linker-only table. This header is not a ruleset body.
 * docs/architecture/ruleset.md.
 */

#ifndef PROTOCOL_RULESET1_H
#define PROTOCOL_RULESET1_H

#include "map/map.h"
#include "queue/queue.h"

#define SIM_RULESET_VERSION 1u

struct sim_ruleset {
	uint32_t version;
	const char *name;
	int (*load)(const char *path, void **state, uint64_t *nbytes);
	void (*apply)(void *state, const proto_action *slot);
	/* image is the proto_map_chunk at the start of the map
	 * image. On entry *count is the capacity of ids. On
	 * success it is the number of ids written.
	 */
	int (*legal_actions)(const struct proto_map_chunk *image,
			     uint64_t observer_id,
			     uint16_t *ids, uint32_t *count);
	/* persist is 0 or 1. The ruleset remembers it. save runs
	 * on the world thread. *bytes is NULL when nothing new is
	 * pending. A non-NULL buffer belongs to the caller. save_result
	 * runs after the store write. ok is 0 when that write failed.
	 */
	void (*set_persist)(int persist);
	int (*save)(void *state, unsigned char **bytes, size_t *nbytes);
	void (*save_result)(int ok);
};

#endif
