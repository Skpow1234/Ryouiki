# Ryouiki - Contract

Public surface of Ryouiki. Everything here is planned (no code yet) and may change
until v1.0.0.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `include/ryouiki/ryouiki.h` | Main header: region registry, focus, hit test, version macros | experimental |
| `include/ryouiki/ryouiki_chakai.h` (proposed name, see Open items) | Optional glue: Chakai msg <-> Ryouiki translation; only with `RYOUIKI_WITH_CHAKAI=ON` | experimental |

Anything under `src/` is internal.

---

## Versioning

- Scheme (same in every Foundation repo): M0 -> v0.1.0, M1 -> v0.2.0, M2 -> v0.3.0, M3 -> v0.4.0.
- All releases are 0.x until v1.0.0: a minor bump MAY break the API. Patch bumps are fixes only.
- v1.0.0 = success metrics in [milestones.md](milestones.md) met and this contract declared stable.
- Version macros in `ryouiki.h`: `RYOUIKI_VERSION_MAJOR`, `RYOUIKI_VERSION_MINOR`, `RYOUIKI_VERSION_PATCH`.
- Exported CMake targets: `Ryouiki::ryouiki` (plain `ryouiki` is also created) and, when `RYOUIKI_WITH_CHAKAI=ON`, `Ryouiki::ryouiki_chakai` (plain `ryouiki_chakai`).
- Consumers pin an exact tag (e.g. `RYOUIKI_TAG`), never a range.
- Upgrade flow: tag Ryouiki first, then each consumer bumps its own `RYOUIKI_TAG`. Ryouiki itself bumps `CHAKAI_TAG` only when the optional glue is enabled.

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| Store lifecycle / `ryouiki_clear`, `ryouiki_add` | experimental | Core of the sketch; policy (clear vs retain) still open |
| Focus (`ryouiki_focus`, `ryouiki_set_focus`, `ryouiki_focus_next`) | experimental | `prev` and blur/focus signalling are M1 deliverables not yet sketched |
| Hit test (`ryouiki_hit`) | experimental | 0 = miss; z-order = registration order (last added wins) |
| Mouse path (own mouse event struct) | experimental | Planned M2; shape not decided |
| Optional Chakai glue | experimental | Planned; depends on Chakai message types |
| Version macros, target names | experimental | Names fixed by the Foundation scheme |

Nothing is `stable` before v1.0.0.

---

## Conventions

- Symbol prefix `ryouiki_`; types `Ryouiki*`; macros `RYOUIKI_*`.
- Ownership: the app owns the `RyouikiStore`; Ryouiki stores only rects and ids, never widget pointers. Exact allocation/lifetime API is an open item.
- Error handling: functions return `int` status or a sentinel id (`0` = miss / none); no `errno`, no `abort`.
- Thread safety: none. A store is used from one thread (the Chakai update/view loop).
- No hidden global state and no console I/O or terminal headers; geometry and focus logic only.
- Coordinates are clamped; absurd values are ignored (see [security.md](security.md)).
- Static library only: source compatibility between tags is the only promise, no ABI promise.

---

## Compatibility

| Ryouiki | Chakai (optional glue only) |
|---------|-----------------------------|
| current (pre-v0.1.0) | >= v0.1.0 (M0); `main` until the first Chakai tag exists |

The core has no upstream. See CHANGELOG.md for per-release notes.

---

## Open items

- Debug overlay drawn with Irodori: not a dependency; whether/how it is offered (separate optional target?) is undecided.
- Which Chakai message types the glue translates, and whether v0.1.0 (M0) of Chakai provides them: `TBD`.
- Exact name/location of the optional glue header and source.
- Store allocation and lifetime API (create/destroy, capacity) is not in the API sketch.
- `ryouiki_focus_prev` and blur/focus signalling (callbacks vs msgs) are not in the API sketch.
- Shape of Ryouiki's own mouse event struct (position, button, move/click).
- Clear-each-frame vs retain policy (docs say "pick one and document it").
- Whether id `0` is reserved as "none / miss" for all APIs.
