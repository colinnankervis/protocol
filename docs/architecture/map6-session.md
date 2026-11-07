# MAP6 session brief

Hand-off for a ruleset6 / MAP6 implementation session.
Companion to docs/architecture/map6.md.

## Already exists (do not redo)

- Full snapshots and deltas (PROTO_VIEW_DELTA, PROTO_VIEW_MORE).
- Version counters: sim_tick, generation, world_version, agent_version.
- Resume-token on commands / RESULT / REJECT.
- Capability-request s-expression path for agents (client still binary).
- Client can apply a matching delta or request full.

## What MAP6 adds (specified, not implemented)

See docs/architecture/map6.md and the matching notes in simulation,
agent, client, and communication.

- World 100x100.
- Every snapshot is a centered 9x9 (entity at local 4,4).
- Chunked with existing PROTO_VIEW_MORE. MORE stays set until the final frame.
- New snapshot header fields: origin/offset, publisher tag, geometry id,
  per-cell generation watermark.
- Deltas still name base_world_version and apply only inside the geometry
  the receiver holds.
- Private on-disk caches are consumer-side, not in the header.

## Do not invent

- Do not change the delta op vocabulary or the capability-request frame.
- Do not build the message host. MAP6 only adds the header fields the
  message host will later merge on.
- Do not change family demux. actor_id is the routing key; MAP6 frames
  must carry it (observing body on snapshot/delta).
- Singleton client and singleton agent are the degenerate case of one
  publisher. The merge routine should accept that now and more publishers later.

## Deliverables

1. Snapshot header gains the four fields. Size asserts updated.
2. Ruleset6 publishes the centered 9x9 and sets MORE correctly.
3. Agent and client each keep one sparse local map and one merge routine.
4. A delta whose base matches is applied; a mismatch requests full.
5. Existing harvest loop still completes on the new window.

## Order

Family demux first (actor_id everywhere), then MAP6, then the message host.
This session can implement MAP6 against the current wire; leave room for
actor_id on the snapshot if demux has not landed yet.
