# Project instructions

- Layouts and codecs only. A same-named type in client, agent, or server is an implementation, not a second definition.
- view/ is bound by docs/architecture/view-context.md. Read it before changing view.h.
- docs/architecture/view-schema.md is the field card, once it exists. view.h remains the layout.
- control/ is the master listener record. login/ is the raw game key on the communication port, bound by docs/architecture/login.md. 
- auth/, handoff/, lock/, log/, map/, mind/, queue/, and schedule/ have no anchor yet. Do not invent one in a header.
- Do not reopen an item marked [rejected] unless the header contradicts it.
- Implementation lands on the code branch. Architecture anchors land on the docs branch.
