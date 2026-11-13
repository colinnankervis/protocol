# MAP6 session brief

Hand-off for a ruleset6 / MAP6 implementation session.
Companion to docs/architecture/map6.md.

## Already in the code

- Full snapshots and deltas (`PROTO_VIEW_DELTA`, `PROTO_VIEW_MORE`).
- Version counters: `sim_tick`, generation, `world_version`, `agent_version`.
- Resume-token on commands, RESULT, and REJECT.
- Capability-request path for agents.
- Client can apply a matching delta or request full.
- STR6, MAP6, and OBJ6 load, and the whole-world memfd image. Side max is 200. The test world is 200×200.
- Communication extracts the centered 9×9 (`proto_view6_window`, 81 `proto_map6_cell` records). `PROTO_VIEW_MORE` stays set until the final frame.
- A Ruleset 6 `OBJECT_REPLACE` outside the window is sent as `OBJECT_REMOVE`. An unknown replace on the client and the worker is an appearance.
- The harvest loop runs on that window.
- One local belief map per login. Communication writes the file. The flag, the path, and the flush are `communication/docs/architecture/map6.md`. The client and the agent hold the image in memory and never a path.

## Not built

- Desires, inspect, and team chat on the message bus. Viewport fan-out is `message/docs/architecture/team-maps.md`. The message process stores no map.

## Do not invent

- Do not put a map store in the message process. It fans a viewport out. Communication merges it.
- Do not add a `families/` directory. `family_id` stays on the identity record and is written 0.
- Do not treat client-side files as authoritative.
- Do not publish the centered 9×9 from the ruleset. The ruleset publishes the whole world. Communication extracts the window.

## Still open

1. Desires, inspect, and team chat. Viewport fan-out is built. The message process stores no map.
