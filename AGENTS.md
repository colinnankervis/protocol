# Project instructions

- Layouts and codecs only. A same-named type in client, agent, or server is an implementation, not a second definition.
- view/ is bound by docs/architecture/view-context.md. Read it before changing view.h.
- docs/architecture/view-schema.md is the field card, once it exists. view.h remains the layout.
- control/ is the master listener record, bound by docs/architecture/control.md. Do not treat a CTL1 frame as the pair's shared memory.
- region/ is the control memfd, bound by docs/architecture/control-region.md. region/region.h is the layout. It is not control/control.h.
- login/ is the raw game key on the communication port, bound by docs/architecture/login.md.
- map/ is the map memfd image, bound by docs/architecture/control-region.md. map.h remains the layout.
- lock/ is the store-push claim table, bound by docs/architecture/control-region.md. lock.h remains the layout. It is not a lock process.
- queue/ is the per-session action queue. The slot layout is queue.h. In this version it is proto_control_region.session[0].queue. The rules are view-context.md and control-region.md.
- auth/, handoff/, log/, mind/, and schedule/ have no anchor yet. Do not invent one in a header.
- Do not reopen an item marked [rejected] unless the header contradicts it.
## Branch rules
- Grok Build CLI sessions work only on the `code` branch (or feature branches off it).
- Never switch to, check out, or write on the `docs` branch.
- Update documentation, AGENTS.md, and other markdown files in the `code` branch alongside the code.
- The `docs` branch is for Grok.com web UI sessions. It is periodically overwritten from the current milestone state of the code side so web sessions see up-to-date results. Do not treat `docs` as a place for ongoing implementation work.
