/* Reference to a stored agent model.
 *
 * Historian/agent stores the bytes. Minds, cultures, and genomes are
 * the three kinds. agent/train writes a new generation. agent/run
 * fetches one by id and installs it. The weight bytes are opaque.
 * They follow proto_mind_install on the wire and they sit in the
 * historian row. The view protocol does not carry them.
 */

#ifndef PROTOCOL_MIND_H
#define PROTOCOL_MIND_H

#include "common.h"

#define PROTO_MIND_MAGIC PROTO_FOURCC('M', 'N', 'D', '1')

enum proto_mind_kind {
	PROTO_MIND_MIND = 1,
	PROTO_MIND_CULTURE = 2,
	PROTO_MIND_GENOME = 3
};

typedef struct proto_mind_ref {
	uint32_t magic;
	uint16_t version;
	uint16_t kind; /* proto_mind_kind */
	uint64_t id;
	uint64_t parent_id;
	uint64_t generation;
	uint64_t content_hash;
	uint32_t byte_length;
	uint32_t reserved;
} proto_mind_ref;

/* Wire install: proto_frame + proto_mind_ref + byte_length bytes.
 * byte_length on the ref is the size of that trailing array.
 */

#endif
