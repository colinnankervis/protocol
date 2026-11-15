# Chat

Follow-up cut after Phase 3 viewport fan-out. Not an action.

## Frame

Ring-slot type `CHAT`.
Payload (length-prefixed):
- from_account (uint64)
- scope (uint8): 1 = team, 2 = world, 3 = whisper
- target (uint64): player account for whisper, otherwise 0
- name (uint8 length, then 32 bytes): sender display name
- target_name (uint8 length, then 32 bytes): whisper display name, otherwise empty
- text (uint16 length + bytes)

Say is not a scope. The record is 96 bytes and the text follows it. The client sends the display names. Communication writes the whisper account into `target`. The bus never stores client scope.
The client socket uses `PROTO_VIEW_CHAT` and the same record. Communication posts that record as the ring payload. A copy on message→comm starts with `proto_msg_chat_dest` (`dest_type`, `dest_id`). Both zero address every bound player session. A caste socket is not a chat destination. The chat record and its text follow. It is not an action and it never enters an affordance register.
