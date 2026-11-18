# Inspect request

Player-only pull. The player asks a body for a readout.
The unit answers with the existing PROTO_VIEW_INSPECT.
No caste writes this frame. No host opcode.

## Frame

PROTO_VIEW_INSPECT_REQUEST. Not a command, not an action.
No resume-token, no world-version, no agent-version.

Payload (in order):

- from_account uint64 (the player who asked)
- actor_id uint64 (the body)
- kind uint8 (0 thought, 1 doctrine, 2 lineage, 3 status)
- correlation_token uint16 length + bytes (1..64)

Length checks only. actor_id 0 or from_account 0 is dropped.
No reject frame is written. Byte cursor, not a padded struct.

## Reply

The unit calls the existing agent_inspect alien.
The resulting PROTO_VIEW_INSPECT carries:

- from_actor_id = the requested body
- to_account = the from_account of this request
- kind = the requested kind
- correlation_token = the echoed token
- body = the sentence

## What stays elsewhere

Desire, spontaneous inspect, capability-request, CAP1, and
viewport fan-out are unchanged.
