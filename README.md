# Ryouiki

**領域** — *region / domain*  
Focus and hit-region manager for the Chakai Stack. C17 static library.

**Requires:** nothing for the core; optional `ryouiki_chakai` target (`RYOUIKI_WITH_CHAKAI`, default OFF) needs Chakai >= v0.1.0. See [docs/relations.md](docs/relations.md#requires).

**Status:** v0.2.0 (M1): region registry (caller-provided storage, stable ids), hit testing
(later registration is on top) and a keyboard focus cycle (set/next/prev, wrap-around, blur/focus
callback). The mouse path and the Chakai glue are not implemented yet; see
[docs/milestones.md](docs/milestones.md).

```c
#include "ryouiki/ryouiki.h"

RyouikiRegion storage[16];
RyouikiStore store;
ryouiki_init(&store, storage, 16);
ryouiki_add(&store, 1, 0, 0, 80, 24);   /* id, x, y, w, h */
ryouiki_add(&store, 2, 10, 5, 20, 8);   /* on top of region 1 */
RyouikiId hit = ryouiki_hit(&store, 12, 6); /* 2; 0 means miss */

ryouiki_focus_next(&store);                   /* Tab: focuses 1 (registration order) */
ryouiki_focus_next(&store);                   /* Tab: focuses 2; the next Tab wraps to 1 */
ryouiki_focus_prev(&store);                   /* Shift+Tab */
```

## Documentation

All project documentation lives in [`docs/`](docs/).

| Doc | What it covers |
|-----|----------------|
| [docs/overview.md](docs/overview.md) | What the project is, in/out of scope, summary |
| [docs/architecture.md](docs/architecture.md) | Suggested layout, API sketch, best approaches, tradeoffs |
| [docs/relations.md](docs/relations.md) | Requires table, place in the stack and relation to other packages |
| [docs/contract.md](docs/contract.md) | Public headers, versioning, API stability |
| [docs/tech-stack.md](docs/tech-stack.md) | Language (C17), build, platform and library choices |
| [docs/milestones.md](docs/milestones.md) | Milestones M0-M3 and success metrics |
| [docs/roadmap.md](docs/roadmap.md) | Backlog of features beyond M3 (not a promise) |
| [docs/security.md](docs/security.md) | Security considerations and threat notes |
| [docs/development.md](docs/development.md) | Build, test and run locally (Podman and native gcc), dependency overrides |

## Root files

- `CMakeLists.txt` - static library `ryouiki` (alias `Ryouiki::ryouiki`), tests, example, install rules
- `include/ryouiki/` - public headers; `src/` - implementation; `tests/` - unit tests; `examples/hit_table.c` / `examples/focus_two_widgets.c` - headless hit-test and Tab-focus demos
- `.github/workflows/ci.yml` - CI (Ubuntu gcc `-Werror` and Windows MSVC, unit tests)
- `CHANGELOG.md` - release notes (versioning policy in [docs/contract.md](docs/contract.md#versioning))
- `Containerfile` - Linux build/test image (Podman or Docker)
- `CONTRIBUTING.md` - rules: compile and test before pushing; at least 5 unit tests per feature (read it before contributing)

## How to reference these docs

- **Inside this repo:** use relative links, e.g. `[architecture](docs/architecture.md)` from the root, or `[relations](relations.md)` between docs.
- **To a section:** append the heading anchor, e.g. `docs/milestones.md#milestones`.
- **From another project:** use plain text `Ryouiki/docs/<doc>.md` or the GitHub URL `https://github.com/Skpow1234/Ryouiki/blob/main/docs/<doc>.md`. Repos are independent; the sibling-folder layout under `Foundation/` is only a local convenience.
- **In chat or commits:** use the short form `Ryouiki/docs/<doc>.md` (for example `Ryouiki/docs/tech-stack.md`).

## Tech stack at a glance

C17. See [docs/tech-stack.md](docs/tech-stack.md) for details.

Build and run: [docs/development.md](docs/development.md) (Podman `Containerfile` included).
