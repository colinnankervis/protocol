# Capability-request (s-expression)

Data-only s-expression packet for agent requests. New frame type.
Reader evaluation is off. This is step 4 of the deferred wire increments.
Resume-token, version counters, and deltas stay as they are.
The human client stays on the binary command path.

## Framing

`PROTO_VIEW_CAPABILITY` carries the s-expression. No eval. The
s-expression bytes are printable ASCII plus whitespace.

On a player socket the payload is the s-expression. On a caste
socket the payload is a 16-byte CAP1 header (`magic`, `reserved` 0,
`actor_id`) followed by the s-expression, and `nbytes` counts both.
`PROTO_CAPABILITY_MAX` (1024) bounds the s-expression, not the
header. Communication strips the header and stores the
s-expression in the session annex. A caste payload that is not
CAP1, or whose header actor is missing or not admitted, is
rejected.

The binary `proto_action` path remains the path the client and
GM tools use for play commands other than a caste capability.
`spawnunit` is action 20 on that path.

## Packet

```lisp
(:capability-request
 :schema-version 1
 :sim-tick ...
 :seq ...
 :agent-id ...
 :world-version ...
 :agent-version ...
 :expiry ...
 :affordance-id move-to
 :arguments (:target ...)
 :preconditions (...)
 :constraints (...)
 :resume-token ...
 :sketch-id ...
 :cursor ...)
```

## Validation this step

- framing / length / printable → reject before parse
- data only, no eval
- schema-version known
- expiry in the future
- world-version / agent-version not stale
- affordance-id registered
- resume-token present and 1..64 bytes

Preconditions and constraints are accepted as lists and not evaluated.
Arguments beyond a target id are not interpreted.

## Coexistence

The agent sends the capability and does not also send a binary
command for that step. On a caste socket the body is the CAP1
actor. The harvest s-expression repeats that id in `:agent-id`.
The client continues to send binary commands.

## Done

- Agent can send a capability-request for move-to, harvest, deposit.
- Simulation accepts, applies or rejects, echoes the resume-token.
- Malformed or stale packet is rejected without eval.
- Harvest loop still completes. Client is unaffected.
