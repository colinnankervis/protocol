# Capability-request (s-expression)

Data-only s-expression packet for agent requests. New frame type.
Reader evaluation is off. This is step 4 of the deferred wire increments.
Resume-token, version counters, and deltas stay as they are.
The human client stays on the binary command path.

## Framing

New type `PROTO_VIEW_CAPABILITY`. Payload is a length-prefixed
s-expression. No eval. Bytes are printable ASCII plus whitespace.

The binary `proto_action` path is unchanged and remains the path the
client and GM tools use.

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

The agent sends only the s-expression. It does not also send a binary
command. The client continues to send binary commands.

## Done

- Agent can send a capability-request for move-to, harvest, deposit.
- Simulation accepts, applies or rejects, echoes the resume-token.
- Malformed or stale packet is rejected without eval.
- Harvest loop still completes. Client is unaffected.
