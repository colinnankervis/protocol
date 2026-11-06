# Family demux

actor_id is the universal routing key and is 1:1 with an entity body.
It exists in places today. This note makes it required on every
snapshot, command, result, reject, and capability-request.

## Family login

Type 3. One TCP connection. Communication loads the family_actor roster,
fans a view out per relevant actor_id, and routes an inbound command
to the worker that owns that body.

## Degenerate cases

A singleton client and a singleton agent are one connection, one actor.
The protocol handles the multiplexed case; they are the single-entry form.

## Where actor_id must be added

Any frame that currently lacks it and is used for routing. The notes in
communication and agent list the concrete sites.
