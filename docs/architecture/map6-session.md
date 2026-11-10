# MAP6 session brief

Hand-off for a ruleset6 / MAP6 implementation session.
Companion to docs/architecture/map6.md.

## Already exists (do not redo)

- Full snapshots and deltas (PROTO_VIEW_DELTA, PROTO_VIEW_MORE).
- Version counters: sim_tick, generation, world_version, agent_version.
- Resume-token on commands / RESULT / REJECT.
- Capability-request path for agents.
- Client can apply a matching delta or request full.

## What MAP6 adds

See docs/architecture/map6.md.

- World 100×100.
- Centered 9×9 snapshots (entity at local 4,4), chunked with PROTO_VIEW_MORE (MORE stays set until final frame).
- Snapshot header: origin/offset, publisher tag, geometry id, per-cell generation watermark.
- Server-side belief maps are the source of truth for what each observer has seen (paths under players/, agents/, families/). Communication threads write them. Client/agent local maps are caches only.
- `flush` means persistence: off = RAM only after initial sim load; on = flush threads write belief maps (and sim).
- Merge routine accepts a sequence of snapshots; single publisher is the degenerate case.

## Do not invent

- Do not build the message-host or team machinery in this cut.
- Do not change caste demux beyond ensuring `actor_id` can appear as a publisher tag. Family fields in STR, MAP, and OBJ stay until the MAP6 pass removes them.
- Do not treat client-side files as authoritative.

## Deliverables

1. Snapshot header gains the four fields. Size asserts updated.
2. Ruleset6 publishes the centered 9×9 and sets MORE correctly.
3. Communication threads maintain and (when flush=on) persist per-observer belief maps.
4. Agent and client each keep one sparse local map (cache) and one multi-publisher merge routine.
5. On login, load server-side belief map when present and geometry matches.
6. Existing harvest loop still completes on the new window.

## Order

Protocol fields and ruleset6 snapshot builder first, then communication belief-map write path, then client/agent merge and cache.
