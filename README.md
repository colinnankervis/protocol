# protocol

layouts and codecs only, included by other repos

Lanes:

- `main` is the integration branch.
- `code`: Grok Build CLI (implementation + living docs/markdowns)
- `docs`: Grok.com web UI (snapshot, overwritten from code milestones)

Merge both lanes back to `main` through a pull request. Do not let `docs` and `code` diverge from `main` for long.
