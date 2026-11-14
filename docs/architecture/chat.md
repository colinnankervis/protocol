# Chat

Follow-up cut after Phase 3 viewport fan-out. Not an action.

## Frame

Ring-slot type `CHAT`.
Payload (length-prefixed):
- from_account (uint64)
- scope (uint8): 0 = say, 1 = team, 2 = world, 3 = whisper
- target (uint64): account id for whisper, otherwise 0
- text (uint16 length + bytes)

The client always sends a fully-qualified frame. The bus never stores client scope.
