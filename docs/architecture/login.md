Login protocol
==============

The first message on the communication daemon's public port.

The client, or an agent thread, presents the raw game key. It does
not present a database name or a role. The port already selected the
game.

The daemon hashes the key with the same fast hash PHP used, finds the
unexpired row in that game's active-player table, and compares in a
length-safe way. It re-reads membership in `core` and attaches the
role it found. A role in the message is not authority.

Success continues into the view protocol. Failure closes the
connection. Both outcomes are logged in the communication log.

An agent session may be marked non-expiring. The message is the same.

This file is the match rule. The website side is auth.md in the
historian repository. The view protocol is a separate document.
