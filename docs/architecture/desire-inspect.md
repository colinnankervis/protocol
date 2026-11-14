# Desire and inspect frames

Public frames on the existing sockets. They ride the message rings.
Message routes them. Communication does not interpret the payload.
No resume-token, no world-version, no agent-version.

## Frame types

- PROTO_VIEW_DESIRE
- PROTO_VIEW_INSPECT

They are not commands and not actions. A desire with to_actor_id 0
or an inspect with to_account 0 is dropped by message. No reject
is written back to the sender in this cut.

## Desire payload (in order)

- from_account uint64
- to_actor_id uint64 (body; 1:1 with an entity)
- compulsion uint8 (0 suggestion, 1 directive, 2 command)
- correlation_token uint16 length + bytes (1..64)
- goal uint16 length + bytes
- constraints uint16 count, then that many length-prefixed symbols
  (uint16 length + bytes each)

## Inspect payload (in order)

- from_actor_id uint64
- to_account uint64
- kind uint8 (0 thought, 1 doctrine, 2 lineage, 3 status)
- correlation_token uint16 length + bytes (0..64)
- body uint16 length + bytes

## Admission

Length checks only. Non-printable bytes in the token or body are not
a new reject in this cut. The same bytes ride the memfd slot.

## What stays elsewhere

Capability-request, CAP1, resume-token, and viewport fan-out are
unchanged. These frames do not advance world_version or agent_version.
