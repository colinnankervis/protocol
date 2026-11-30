# Project instructions

- Layouts and codecs only. A same-named type in client, agent, or server is an implementation, not a second definition.
- view/ is bound by docs/architecture/view-context.md. Read it before changing view.h.
- docs/architecture/view-schema.md is the field card, once it exists. view.h remains the layout.
- control/ is the master listener record, bound by docs/architecture/control.md. Do not treat a CTL1 frame as the core_daemons shared memory.
- region/ is the control memfd, bound by docs/architecture/control-region.md. region/region.h is the layout. It is not control/control.h.
- login/ is the raw game key on the communication port, bound by docs/architecture/login.md.
- map/ is the map memfd image, bound by docs/architecture/control-region.md. map.h remains the layout.
- lock/ is the store-push claim table, bound by docs/architecture/control-region.md. lock.h remains the layout. It is not a lock process.
- queue/ is the per-session action queue. The slot layout is queue.h. One session is proto_control_region.session[i].queue. The cap is PROTO_CONTROL_REGION_SESSION_CAP. The rules are view-context.md and control-region.md. Applying a slot and listing legal actions is the ruleset contract, docs/architecture/ruleset.md.
- rulesets/ is the ruleset contract, bound by docs/architecture/ruleset.md. rulesets/ruleset_contract.h is the struct. rulesets/ruleset6.h declares sim_ruleset6_export. A later ruleset adds its own header and its own export. Neither file is a ruleset body.
- Do not reopen an item marked [rejected] unless the header contradicts it.

## Branch rules

- Work on `code`. That branch is the source of truth for the programs and the notes. Update markdown there.
- `docs` is the branch the Grok.com web UI pushes. A session may add markdown under `docs/architecture` there. `merge-to-main.sh docs` merges that branch into `main`. `merge-to-main.sh code` merges `code` into `main`. Then `sync-lanes.sh` brings `main` back into `code` and `docs`.

## Architecture notes

Each decision has one owner. Another repository keeps a note only when that process does something the owner does not already say.

| Decision | Owner |
|---|---|
| Frame layouts, action ids, result codes | protocol |
| Movement, harvest, affordances, the store, the entity set | ruleset |
| Tick, queue, save thread, which export runs | simulation |
| What is extracted and sent on a session | communication |
| Drawing and keys | client |
| Readout and the script worker | agent |
| Tables and grants | historian |
| Process spawn and game.conf | master |
| Shared maps and desires, once those exist | message |
| Utility to create map-trees and stores | map_creator |


This repository owns protocol. Do not restate another owner's decision. Do not move or delete architecture notes unless this session was asked to sort documents. An unbuilt phase stays.
