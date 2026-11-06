# Resume-token on the binary command path

Mandatory non-empty resume-token on every `PROTO_VIEW_COMMAND`.
Echoed on `PROTO_VIEW_RESULT` and on `PROTO_VIEW_REJECT`.
This is the first of the four deferred wire increments. No deltas,
no new version counters, no s-expression packet in this step.

## Layout

Extend the existing structs. Do not add a side channel.

`proto_action` (queue/queue.h) gains a fixed token field:

```c
#define PROTO_RESUME_TOKEN_MAX 64u

typedef struct proto_action {
    uint64_t seq;
    uint64_t actor_id;
    uint16_t action_id;
    uint16_t token_len;          /* 1..PROTO_RESUME_TOKEN_MAX */
    uint32_t reserved1;
    int32_t x;
    int32_t y;
    uint64_t target_id;
    uint8_t resume_token[PROTO_RESUME_TOKEN_MAX];
} proto_action;
```

`proto_view_result` and the REJECT payload gain the same token field
so the echo is a copy, not a lookup.

Token bytes are printable ASCII. Bytes past `token_len` are zero.
`token_len` 0 is illegal on a command.

## Rules

- Communication rejects a COMMAND whose `token_len` is 0 or greater
  than `PROTO_RESUME_TOKEN_MAX` with `PROTO_VIEW_REJECT_BAD_FIELD`.
- On accept, communication copies the token into the queue slot.
- Simulation copies the token from the applied slot onto the RESULT
  it emits.
- Communication copies the token onto a REJECT it emits for that command.
- The agent path fills the token from the Lisp sketch.
- The human client and every fixture fill a synthetic token
  (monotonic counter or fixed prefix plus sequence). Empty is not legal.
- Old 40-byte slots are gone. This is a coordinated layout change.

## Done

- A command with a zero-length token is rejected.
- A command with a token is accepted; the RESULT and any REJECT echo
  the same bytes.
- The agent harvest loop still completes and still rebinds on a
  destroyed deer; the echoed token matches the one Lisp sent.
- The curses client and the slice fixture send a non-empty token and
  still function.
