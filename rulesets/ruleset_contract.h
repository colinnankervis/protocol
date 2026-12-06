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

#define SIM_RULESET_VERSION 3u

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
	/* Bit 0 writes the file. 0 writes nothing. 1 writes one STR6
	 * file: the cells and the entities together. Higher bits are
	 * private to the ruleset. A later ruleset uses this struct
	 * and its own export. save runs on the world thread.
	 * *bytes is NULL when the file has nothing new. The caller
	 * owns a non-NULL buffer. save_result runs after the write.
	 * ok is 0 when that write failed.
	 */
	void (*set_persist)(int mode);
	int (*save)(void *state, unsigned char **bytes, size_t *nbytes);
	void (*save_result)(int ok);
	/* Does not read the live world. paint is 100 coarse bytes,
	 * row-major, or NULL for the noise fill. 0 is unpainted.
	 * 1..5 are terrain. Each edge is 10 block types or NULL.
	 * NULL means that side has no outside cells. A block type
	 * is a land/water test and is not written into the leaf.
	 * *bytes is a STR6 the caller frees. 0 on success.
	 */
	int (*generate)(uint64_t seed, uint32_t leaf_index,
			const uint8_t *paint,
			const uint8_t *north, const uint8_t *east,
			const uint8_t *south, const uint8_t *west,
			unsigned char **bytes, size_t *nbytes);
};

#endif
