# Phase 2a: Family key sharing and actor_id tagging

Protocol / communication-daemon side of family support. Companion to the agent note `phase2b-worker-demux.md`.

## Family login

Login type `PROTO_LOGIN_AGENT_FAMILY` (3). The communication daemon matches the key against the game’s `family` table, loads the `family_actor` roster (capped), and sends HELLO with the family account id.

A family may open any number of concurrent TCP connections, each authenticating with the same family key. The key identifies the connection as belonging to that family. After login, the daemon does not care which worker owns which script; it only cares about the mapping of `entity_id` to `actor_id`.

## actor_id as universal routing key

`actor_id` is 1:1 with an entity body. It is required on every frame used for routing:

- snapshot
- command
- result
- reject
- capability-request
- delta (when present)

The daemon:

- fans a view out per relevant `actor_id` (or tags a shared view),
- routes an inbound command to the connection that currently owns that `actor_id`,
- echoes `actor_id` on every RESULT and REJECT.

A singleton client or singleton agent is the one-connection, one-actor degenerate case of the same rules.

## Coexistence with existing wire increments

Resume-token, world-version / agent-version, deltas, and capability-request stay as they are. `actor_id` is added to the frames that currently lack it. The human client continues to use the binary command path; the agent path continues to use capability-request (or binary) with the token and versions.

## Done

- Multiple concurrent logins with the same family key are accepted.
- Every routing frame carries `actor_id`.
- Views are fanned (or tagged) by `actor_id`.
- Commands are routed by `actor_id` to the owning connection.
- RESULT and REJECT echo both the resume-token and the `actor_id`.
- The harvest loop still completes for a singleton agent.
- A family with two workers can each receive views and send commands for the `actor_id`s they own.

No live `actor_id`s are stored in MySQL. The daemon learns ownership from the connections themselves (or from a lightweight registration message) at runtime.
