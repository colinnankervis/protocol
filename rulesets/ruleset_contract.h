/* Ruleset contract. The simulation daemon is the mechanism.
 * A ruleset is the policy: the map, the physics, time, and
 * the affordances. Private state stays behind the void pointer.
 * Registration is the ruleset's export. There is no constructor
 * and no linker-only table. This header is not a ruleset body.
 * docs/architecture/ruleset.md.
 */

#ifndef PROTOCOL_RULESET_CONTRACT_H
#define PROTOCOL_RULESET_CONTRACT_H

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
	/* mode 0 writes nothing. mode 1 writes the entity file.
	 * mode 2 also writes the cells file when a cell changed.
	 * save and save_map run on the world thread. *bytes is NULL
	 * when that file has nothing new. The caller owns a non-NULL
	 * buffer. save_result and save_map_result run after the
	 * matching write. ok is 0 when that write failed.
	 */
	void (*set_persist)(int mode);
	int (*save)(void *state, unsigned char **bytes, size_t *nbytes);
	void (*save_result)(int ok);
	int (*save_map)(void *state, unsigned char **bytes, size_t *nbytes);
	void (*save_map_result)(int ok);
};

#endif
