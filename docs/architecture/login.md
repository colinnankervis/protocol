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
(`LGN1`), version `PROTO_LAYOUT_VERSION`, and `nbytes` 32.
`reserved` is 0. The payload is one `proto_login_key`: the 32 raw
key bytes and nothing else. The record is `login/login.h`.

Type `PROTO_LOGIN_KEY` (1) is a player key. The communication
daemon matches `active_player`. Type `PROTO_LOGIN_AGENT` (2) is an
agent key. It matches that game's `agent` table. Type
`PROTO_LOGIN_AGENT_FAMILY` (3) is a family key. It matches that
game's `family` table. The frame is otherwise the same. The type
is how the daemon chooses the table. It is also the
concurrent-login rule, decided in `phase2a-family-protocol.md`.

Type 2 admits one live connection for that agent key. A second
login of the key is refused. Type 3 admits one live connection
per loaded caste of that family key. `caste.id` selects among
them and is presented after this frame, not inside it. A type 2
or type 3 success does not `ENTER`. The daemon still closes a
second family login and still `ENTER`s both. Those two behaviors
change with `phase2a-family-protocol.md`. The bytes of this
frame do not.

`LGN1` is not `CTL1` and not `VEW1`. A control message cannot parse
as a login. A login cannot parse as a view frame.

Match
-----

The daemon hashes the 32 raw key bytes with SHA-256 and compares
the 64 lowercase hex characters in a length-safe way.

A player login finds the unexpired row in that game's active-player
table. It re-reads membership in `core` and attaches the role it
found. A role in the message is not authority. There is no role in
the message. A bad key, an expired row, or a failed membership
re-read closes the socket.

An agent login finds the hash in that game's `agent` table. It does
not check expiry and it does not re-read membership. A bad key
closes the socket. There is no error body and no error record.

A family login finds the hash in that game's `family` table. It
does not check expiry and it does not re-read membership. A second
login of that family is accepted. The roster starts empty. The
daemon does not load `family_actor`. A bad key closes the socket.
There is no error body and no error record. The roster is not on
this frame. System-frame widths stay TBD.

Success
-------

On success the communication daemon speaks first. It sends one view
frame: magic `PROTO_VIEW_MAGIC` (`VEW1`), version
`PROTO_LAYOUT_VERSION`, type `PROTO_VIEW_HELLO` (1), `reserved` 0,
and `nbytes` the size of one `proto_view_hello`. The payload is
filled from the row it matched.

`token.bytes` are zero. The raw key is not echoed.

For a player, `token.account_id` is the user id on that row.
`token.kind` is the membership role just re-read. `master` is
`PROTO_ACCOUNT_GAME_MASTER`. `member` is `PROTO_ACCOUNT_PLAYER`.
Any other result of that re-read closes the socket.
`token.expires_unix` is that row's expiry, as unix seconds. That
value is the expiry at login. A later heartbeat does not send
another HELLO. A non-expiring player row, or a player row with no
expiry, closes the socket.

For an agent, `token.account_id` is `PROTO_AGENT_ACTOR_BASE` plus
the `agent.id` on the matched row. `token.kind` is
`PROTO_ACCOUNT_AGENT`. `token.expires_unix` is 0. The agent row
has no expiry column. An id of 0, or an id at or above
`PROTO_AGENT_ACTOR_BASE`, closes the socket so the shifted id
stays below the player-object base.

For a family, `token.account_id` is `PROTO_FAMILY_ACTOR_BASE` plus
the `family.id` on the matched row. That base is `1<<30`, below
the agent band. `token.kind` is `PROTO_ACCOUNT_FAMILY`.
`token.expires_unix` is 0. An id of 0, or an id that would reach
`PROTO_AGENT_ACTOR_BASE`, closes the socket.

`token.reserved0` and `token.reserved1` are zero. `game_id` is the
catalog id of the port the daemon already owns. `name_len` is
0..32. `name` holds that many bytes and the rest of the 32 are
zero. `name_reserved` and `name_tail` are zero. The record is 104
bytes. A player name comes from `player_profile.display_name`.
An agent name comes from `agent_profile.agent_name`, or from
`agent.agent_name` when that profile row is missing. A family
name is `family.family_name`. An empty profile name is `name_len`
0. The name is not a role and the client does not send it.

The client learns its account id from that record. After either
login the daemon continues with the ordinary view frames:
snapshot, actions, command, heartbeat, and say.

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
