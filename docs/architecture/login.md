Login protocol
==============

The first message on the communication daemon's public port.

The client, or an agent thread, presents the raw game key. It does
not present a database name or a role. The port already selected the
game. This is not a view HELLO. A view HELLO names an account, a
kind, and a game, and the client does not get to claim them. This
is not the handoff record. That header is the old Door path. The
Door is gone, and that header is not anchored.

Bytes
-----

One `proto_frame` (`common.h`) with magic `PROTO_LOGIN_MAGIC`
(`LGN1`), version `PROTO_LAYOUT_VERSION`, type `PROTO_LOGIN_KEY`
(1), and `nbytes` 32. `reserved` is 0. The payload is one
`proto_login_key`: the 32 raw key bytes and nothing else. The
record is `login/login.h`.

`LGN1` is not `CTL1` and not `VEW1`. A control message cannot parse
as a login. A login cannot parse as a view frame.

Match
-----

The daemon hashes the key with the same fast hash PHP used, finds
the unexpired row in that game's active-player table, and compares
in a length-safe way. It re-reads membership in `core` and attaches
the role it found. A role in the message is not authority. There is
no role in the message.

A bad key, an expired row, or a failed membership re-read closes
the socket. There is no error body and no error record.

Success
-------

On success the communication daemon speaks first. It sends one view
frame: magic `PROTO_VIEW_MAGIC` (`VEW1`), version
`PROTO_LAYOUT_VERSION`, type `PROTO_VIEW_HELLO` (1), `reserved` 0,
and `nbytes` the size of one `proto_view_hello`. The payload is
filled from the row it matched.

`token.bytes` are zero. The raw key is not echoed. `token.account_id`
is the user id on that row. `token.kind` is the membership role just
re-read. `master` is `PROTO_ACCOUNT_GAME_MASTER`. `member` is
`PROTO_ACCOUNT_PLAYER`. Any other result of that re-read closes the
socket. `token.expires_unix` is that row's expiry, as unix seconds.
That value is the expiry at login. A later heartbeat does not send
another HELLO.
`token.reserved0` and `token.reserved1` are zero. `game_id` is the
catalog id of the port the daemon already owns.

The client learns its account id from that record.

An agent session may be marked non-expiring. The login message is
the same. A non-expiring row, or a row with no expiry, closes the
socket. No sentinel is written into `token.expires_unix`.

The hash
--------

The hash is SHA-256 of the 32 raw key bytes, stored as 64 lowercase
hex characters. There is no salt. PHP and the communication daemon
use that hash. It is not `password_hash`. `password_hash` stays on
the website password.

Both outcomes are logged in the communication log.

This file is the match rule. The record is `login/login.h`. The
website side is auth.md in the historian repository. The view
protocol is a separate document.
