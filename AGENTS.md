# Project instructions

- Layouts and codecs only. A same-named type in client, agent, or server is an implementation, not a second definition.
- view/ is bound by docs/architecture/view-context.md. Read it before changing view.h.
- docs/architecture/view-schema.md is the field card, once it exists. view.h remains the layout.
- control/ is the master listener record, bound by docs/architecture/control.md. Do not treat a CTL1 frame as the pair's shared memory.
- region/ is the control memfd, bound by docs/architecture/control-region.md. region/region.h is the layout. It is not control/control.h.
- login/ is the raw game key on the communication port, bound by docs/architecture/login.md.
- map/ is the map memfd image, bound by docs/architecture/control-region.md. map.h remains the layout.
- lock/ is the store-push claim table, bound by docs/architecture/control-region.md. lock.h remains the layout. It is not a lock process.
- queue/ is the per-session action queue. The slot layout is queue.h. One session is proto_control_region.session[i].queue. The cap is PROTO_CONTROL_REGION_SESSION_CAP. The rules are view-context.md and control-region.md. Applying a slot and listing legal actions is the ruleset contract, docs/architecture/ruleset.md.
- rulesets/ is the ruleset contract, bound by docs/architecture/ruleset.md. rulesets/ruleset1.h is the layout. rulesets/ruleset3.h declares sim_ruleset3_export. rulesets/ruleset4.h declares sim_ruleset4_export. rulesets/ruleset5.h declares sim_ruleset5_export. None of those files is a ruleset body.
- auth/, handoff/, log/, mind/, and schedule/ have no anchor yet. Do not invent one in a header.
- Do not reopen an item marked [rejected] unless the header contradicts it.

## Branch rules

- Work on `code`. That branch is the source of truth for the programs and the notes. Update markdown there.
- `docs` is for the grok.com web UI. A discussion there may add a new context file. Bring that new file to `main`, then into `code`. Do not take any other change from `docs`.
- Overwrite `docs` from `main` after `code` is merged. Do not merge `docs` into `main` or `code`.
