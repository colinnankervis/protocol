/* Two SPSC rings per game. The master creates one memfd for each
 * direction and passes both to communication and to message.
 *
 * Communication's bus thread is the only producer of comm → message
 * and the only consumer of message → comm. Message's router thread
 * is the other end. Session threads do not map these rings.
 *
 * A slot is a 16-byte header and then a payload. length is the
 * payload size and does not include the header. type 1 is a
 * viewport. type 2 is chat. type 3 is a desire, type 4 is an
 * inspect, and type 5 is an inspect request. Those payloads are
 * proto_msg_chat_dest and then the public record, unchanged.
 * type 6 is a subscribe. Its payload is proto_msg_subscribe.
 * team_id in the header is the team for a viewport or a subscribe.
 * team_id 0 on a subscribe removes that login. reserved is 0.
 *
 * The viewport payload begins with proto_msg_route and then
 * nobj proto_map_object records and nobj proto_msg_name records.
 * The cells are the published 9×9. The route names the destination
 * login. It is not a view frame.
 * A suffix may follow the names: proto_msg_pack_hdr, then count
 * proto_msg_pack records. The old length, with no suffix, is still
 * a viewport. Any other length is dropped. Names are not in the
 * pack. count 0 is an empty container. The object id is the
 * container's plain id.
 */

#ifndef PROTOCOL_MESSAGE_BUS_H
#define PROTOCOL_MESSAGE_BUS_H

#include "view/view.h"

#include <stdatomic.h>
#include <stddef.h>
#include <string.h>

#define PROTO_MSG_MAGIC PROTO_FOURCC('M', 'S', 'G', '1')
#define PROTO_MSG_VERSION 1u
#define PROTO_MSG_SLOTS 256u
#define PROTO_MSG_SLOT 16384u
#define PROTO_MSG_HEAD 64u
#define PROTO_MSG_TYPE_VIEWPORT 1u
#define PROTO_MSG_TYPE_CHAT 2u
#define PROTO_MSG_TYPE_DESIRE 3u
#define PROTO_MSG_TYPE_INSPECT 4u
#define PROTO_MSG_TYPE_INSPECT_REQUEST 5u
#define PROTO_MSG_TYPE_SUBSCRIBE 6u

#define PROTO_MSG_BYTES                                                        \
	(PROTO_MSG_HEAD + (size_t)PROTO_MSG_SLOTS * (size_t)PROTO_MSG_SLOT)

typedef struct proto_msg_ring {
	uint32_t magic;
	uint32_t version;
	uint32_t slot_count;
	uint32_t slot_bytes;
	uint32_t post;
	uint32_t pull;
	uint32_t reserved0;
	uint32_t reserved1;
	uint32_t max_occupancy; /* producer, sticky high-water */
	uint32_t last_threshold; /* logger, 0/5/10/25/50/75/90/95/100 */
} proto_msg_ring;

typedef struct proto_msg_slot {
	uint32_t length;
	uint32_t type;
	uint32_t team_id;
	uint32_t reserved;
} proto_msg_slot;

/* dest_type and source_type are team_member.login_type.
 * dest_id and source_id are login_id. source_slot is the
 * publishing communication session. nobj is the object count
 * that follows the cells. generation and sim_tick are the
 * published counters from the stitched window.
 */
typedef struct proto_msg_route {
	uint32_t dest_type;
	uint32_t source_slot;
	uint64_t dest_id;
	uint64_t source_id;
	uint32_t source_type;
	uint32_t nobj;
	uint64_t generation;
	uint64_t sim_tick;
	struct proto_view6_window win;
	struct proto_map6_cell cells[PROTO_VIEW6_CELLS];
} proto_msg_route;

typedef struct proto_msg_name {
	uint16_t name_len;
	uint16_t reserved;
	char name[PROTO_MAP6_NAME_MAX];
} proto_msg_name;

/* Optional suffix after the name records. Not stored in a belief file. */
typedef struct proto_msg_pack_hdr {
	uint32_t count;
	uint32_t reserved;
} proto_msg_pack_hdr;

typedef struct proto_msg_pack {
	uint64_t object_id;
	uint32_t count;
	uint32_t cap;
	uint64_t item_id[PROTO_MAP6_CARGO_CAP];
	uint32_t item_kind[PROTO_MAP6_CARGO_CAP];
	int32_t item_qty[PROTO_MAP6_CARGO_CAP];
} proto_msg_pack;

/* Message writes this in front of the chat record on the copy it
 * posts back. dest_type 0 and dest_id 0 address every bound player
 * session. A caste socket is not a chat destination. The chat record
 * and its text follow, unchanged.
 */
typedef struct proto_msg_chat_dest {
	uint32_t dest_type;
	uint32_t reserved;
	uint64_t dest_id;
} proto_msg_chat_dest;

/* Communication posts this when a login's announced team changes.
 * login_type is 1 or 2. login_id is that login. reserved is 0.
 * The slot header carries the team. team_id 0 removes the login.
 * Message does not forward this slot.
 */
typedef struct proto_msg_subscribe {
	uint32_t login_type;
	uint32_t reserved;
	uint64_t login_id;
} proto_msg_subscribe;

_Static_assert(sizeof(struct proto_msg_ring) <= PROTO_MSG_HEAD, "msg ring head");
_Static_assert(sizeof(struct proto_msg_slot) == 16u, "msg slot header");
_Static_assert(sizeof(struct proto_msg_name) == 36u, "msg name");
_Static_assert(sizeof(struct proto_msg_pack_hdr) == 8u, "msg pack hdr");
_Static_assert(sizeof(struct proto_msg_pack) == 144u, "msg pack");
_Static_assert(sizeof(struct proto_msg_route) +
		       PROTO_VIEW_MAX_OBJECTS * sizeof(struct proto_map_object) +
		       PROTO_VIEW_MAX_OBJECTS * sizeof(struct proto_msg_name) +
		       sizeof(struct proto_msg_pack_hdr) +
		       32u * sizeof(struct proto_msg_pack) <=
		   PROTO_MSG_SLOT - sizeof(struct proto_msg_slot),
	       "viewport and packs fit");

/* Bytes before an optional pack suffix. */
static inline size_t proto_msg_viewport_base(uint32_t nobj)
{
	return sizeof(struct proto_msg_route) +
	       (size_t)nobj * sizeof(struct proto_map_object) +
	       (size_t)nobj * sizeof(struct proto_msg_name);
}

/* 0 the length is a viewport. The suffix may be absent.
 * -1 the length matches neither shape. *packs points into payload.
 */
static inline int proto_msg_viewport_ok(const void *payload, uint32_t length, uint32_t nobj,
					uint32_t *npack, const struct proto_msg_pack **packs)
{
	size_t base;
	const struct proto_msg_pack_hdr *hdr;

	if (npack != NULL)
		*npack = 0;
	if (packs != NULL)
		*packs = NULL;
	if (nobj > PROTO_VIEW_MAX_OBJECTS || payload == NULL)
		return -1;
	base = proto_msg_viewport_base(nobj);
	if ((size_t)length == base)
		return 0;
	if ((size_t)length < base + sizeof *hdr)
		return -1;
	hdr = (const struct proto_msg_pack_hdr *)((const unsigned char *)payload + base);
	if (hdr->reserved != 0 || hdr->count > 32u)
		return -1;
	if ((size_t)length != base + sizeof *hdr + (size_t)hdr->count * sizeof(struct proto_msg_pack))
		return -1;
	if (npack != NULL)
		*npack = hdr->count;
	if (packs != NULL)
		*packs = (const struct proto_msg_pack *)(hdr + 1);
	return 0;
}
_Static_assert(sizeof(struct proto_msg_chat_dest) == 16u, "chat dest");
_Static_assert(offsetof(struct proto_msg_chat_dest, dest_id) == 8u, "chat dest id");
_Static_assert(sizeof(struct proto_msg_subscribe) == 16u, "subscribe");
_Static_assert(offsetof(struct proto_msg_subscribe, login_id) == 8u, "subscribe id");
_Static_assert(offsetof(struct proto_msg_ring, post) == 16u, "msg post");
_Static_assert(offsetof(struct proto_msg_ring, max_occupancy) == 32u, "msg high water");
_Static_assert(offsetof(struct proto_msg_ring, last_threshold) == 36u, "msg threshold");
_Static_assert(sizeof(struct proto_msg_ring) == 40u, "msg ring head");
_Static_assert(offsetof(struct proto_msg_slot, team_id) == 8u, "msg team");

static inline uint32_t proto_msg_load(const uint32_t *word)
{
	return atomic_load_explicit((const _Atomic uint32_t *)word, memory_order_acquire);
}

static inline void proto_msg_store(uint32_t *word, uint32_t value)
{
	atomic_store_explicit((_Atomic uint32_t *)word, value, memory_order_release);
}

static inline unsigned char *proto_msg_slot_at(void *ring, uint32_t index)
{
	return (unsigned char *)ring + PROTO_MSG_HEAD +
	       (size_t)(index % PROTO_MSG_SLOTS) * PROTO_MSG_SLOT;
}

static inline void proto_msg_note_occ(struct proto_msg_ring *head, uint32_t occ)
{
	uint32_t prev = atomic_load_explicit((_Atomic uint32_t *)&head->max_occupancy,
					     memory_order_relaxed);

	if (occ > prev)
		atomic_store_explicit((_Atomic uint32_t *)&head->max_occupancy, occ,
				      memory_order_relaxed);
}

/* 0 posted. -1 the ring is full or the payload does not fit.
 * Does not block. The caller drops a refusal.
 */
static inline int proto_msg_post(void *ring, uint32_t type, uint32_t team_id,
				 const void *payload, uint32_t length)
{
	struct proto_msg_ring *head = ring;
	uint32_t post;
	uint32_t pull;
	struct proto_msg_slot slot;
	unsigned char *dst;

	if (ring == NULL || (payload == NULL && length != 0))
		return -1;
	if (length > PROTO_MSG_SLOT - sizeof slot)
		return -1;
	post = atomic_load_explicit((_Atomic uint32_t *)&head->post, memory_order_relaxed);
	pull = proto_msg_load(&head->pull);
	if (post - pull >= PROTO_MSG_SLOTS) {
		proto_msg_note_occ(head, PROTO_MSG_SLOTS);
		return -1;
	}
	dst = proto_msg_slot_at(ring, post);
	memset(&slot, 0, sizeof slot);
	slot.length = length;
	slot.type = type;
	slot.team_id = team_id;
	memcpy(dst, &slot, sizeof slot);
	if (length != 0)
		memcpy(dst + sizeof slot, payload, length);
	if (sizeof slot + (size_t)length < PROTO_MSG_SLOT)
		memset(dst + sizeof slot + length, 0,
		       PROTO_MSG_SLOT - sizeof slot - (size_t)length);
	proto_msg_note_occ(head, post - pull + 1u);
	proto_msg_store(&head->post, post + 1u);
	return 0;
}

/* 1 copied a slot. 0 the ring is empty. -1 the arguments are unusable.
 * out_n is the payload capacity. *length is the payload size.
 */
static inline int proto_msg_pull(void *ring, uint32_t *type, uint32_t *team_id,
				 void *out, uint32_t out_n, uint32_t *length)
{
	struct proto_msg_ring *head = ring;
	uint32_t post;
	uint32_t pull;
	struct proto_msg_slot slot;
	unsigned char *src;

	if (ring == NULL || type == NULL || team_id == NULL || length == NULL)
		return -1;
	pull = atomic_load_explicit((_Atomic uint32_t *)&head->pull, memory_order_relaxed);
	post = proto_msg_load(&head->post);
	if (pull == post)
		return 0;
	src = proto_msg_slot_at(ring, pull);
	memcpy(&slot, src, sizeof slot);
	if (slot.reserved == 0 && slot.length <= PROTO_MSG_SLOT - sizeof slot &&
	    slot.length <= out_n && (slot.length == 0 || out != NULL)) {
		if (slot.length != 0)
			memcpy(out, src + sizeof slot, slot.length);
		*type = slot.type;
		*team_id = slot.team_id;
		*length = slot.length;
		proto_msg_store(&head->pull, pull + 1u);
		return 1;
	}
	proto_msg_store(&head->pull, pull + 1u);
	return -1;
}

#endif
