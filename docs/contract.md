# Ryouiki - Contract

Public surface of Ryouiki. The M0 part (region registry + hit test, v0.1.0) is
implemented; focus, mouse and the Chakai glue are still planned. Everything may
change until v1.0.0.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `include/ryouiki/ryouiki.h` | Main header: region registry, hit test, version macros (focus arrives with M1) | experimental |
| `include/ryouiki/ryouiki_chakai.h` (proposed name, see Open items) | Optional glue: Chakai msg <-> Ryouiki translation; only with `RYOUIKI_WITH_CHAKAI=ON`. Not present yet | experimental |

Anything under `src/` is internal.

---

## Versioning

- Scheme (same in every Foundation repo): M0 -> v0.1.0, M1 -> v0.2.0, M2 -> v0.3.0, M3 -> v0.4.0.
- All releases are 0.x until v1.0.0: a minor bump MAY break the API. Patch bumps are fixes only.
- v1.0.0 = success metrics in [milestones.md](milestones.md) met and this contract declared stable.
- Version macros in `ryouiki.h`: `RYOUIKI_VERSION_MAJOR`, `RYOUIKI_VERSION_MINOR`, `RYOUIKI_VERSION_PATCH` (kept in sync with `project(Ryouiki VERSION ...)` by the `version` unit test).
- Exported CMake targets: `Ryouiki::ryouiki` (plain `ryouiki` is also created) and, when `RYOUIKI_WITH_CHAKAI=ON` (not implemented yet), `Ryouiki::ryouiki_chakai` (plain `ryouiki_chakai`).
- Consumers pin an exact tag (e.g. `RYOUIKI_TAG`), never a range.
- Upgrade flow: tag Ryouiki first, then each consumer bumps its own `RYOUIKI_TAG`. Ryouiki itself bumps `CHAKAI_TAG` only when the optional glue is enabled.

---

## API (v0.1.0 / M0)

```c
typedef uint32_t RyouikiId;                 /* 0 (RYOUIKI_ID_NONE) = none / miss, reserved */
typedef struct { RyouikiId id; int x, y, w, h; } RyouikiRegion;
typedef struct RyouikiStore { RyouikiRegion *regions; size_t capacity; size_t count; } RyouikiStore;

int       ryouiki_init(RyouikiStore *s, RyouikiRegion *storage, size_t capacity);
void      ryouiki_clear(RyouikiStore *s);
int       ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h);
int       ryouiki_remove(RyouikiStore *s, RyouikiId id);
size_t    ryouiki_count(const RyouikiStore *s);
int       ryouiki_get(const RyouikiStore *s, RyouikiId id, RyouikiRegion *out);
RyouikiId ryouiki_hit(const RyouikiStore *s, int col, int row);   /* 0 = miss */
```

Status codes: `RYOUIKI_OK` (0), `RYOUIKI_ERR_INVALID` (-1), `RYOUIKI_ERR_FULL` (-2),
`RYOUIKI_ERR_DUPLICATE` (-3), `RYOUIKI_ERR_NOT_FOUND` (-4).

`ryouiki_init`, `ryouiki_remove`, `ryouiki_get`, `ryouiki_count` and the
`RyouikiRegion`/`RyouikiStore` struct layout go beyond the API sketch in
[architecture.md](architecture.md#api-sketch); they were needed to answer the
"allocation and lifetime" open item without hidden allocation (see Decisions).

### Semantics

| Topic | Rule |
|-------|------|
| Rectangle | Columns `[x, x + w)` and rows `[y, y + h)`: half-open. Left/top edge inside, right/bottom edge outside. Negative `x`/`y` are allowed |
| Valid region | `id != 0`, `w > 0`, `h > 0`, and `x + w` / `y + h` fit in `int`. Anything else: `RYOUIKI_ERR_INVALID`, store unchanged |
| Overlap / z-order | **Later registration is on top.** `ryouiki_hit` returns the most recently registered region containing the point. Id value, size and position never matter. Regions that only touch at an edge do not overlap |
| Check order in `add` | `INVALID` (NULL store, id 0, size, edge overflow), then `DUPLICATE`, then `FULL` |
| Duplicate ids | Rejected (`RYOUIKI_ERR_DUPLICATE`); the existing region is kept untouched |
| Id stability | Ids are chosen by the app and are never renamed, renumbered or recycled by Ryouiki. `remove`/`clear` do not affect other ids. A removed id may be registered again; that is a new registration and goes on top |
| `remove` | Preserves the relative order (z-order) of the remaining regions. Unknown id (including 0): `NOT_FOUND`. NULL store: `INVALID`. O(count) |
| `clear` | O(1). Keeps the storage binding and capacity. NULL is a no-op |
| `hit` | Pure query, O(count). Accepts every `int` point (no clamping, no overflow). Miss, empty store and NULL store all return 0 |
| Retain vs rebuild | Both work: apps may `clear` and re-`add` each frame (recommended, simplest) or keep the store and `add`/`remove` incrementally |
| Determinism | No clocks, no randomness, no global state: same calls give the same results on every platform |

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| Store lifecycle (`ryouiki_init`, `ryouiki_clear`, `ryouiki_add`, `ryouiki_remove`, `ryouiki_count`, `ryouiki_get`) | experimental | Implemented in v0.1.0. The public struct layout of `RyouikiStore` may become opaque before v1.0.0; do not touch its fields |
| Focus (`ryouiki_focus`, `ryouiki_set_focus`, `ryouiki_focus_next`) | experimental | Still only a sketch (M1); `prev` and blur/focus signalling are M1 deliverables not yet sketched. Not in v0.1.0 |
| Hit test (`ryouiki_hit`) | experimental | Implemented in v0.1.0; 0 = miss; z-order = registration order (last added wins) |
| Mouse path (own mouse event struct) | experimental | Planned M2; shape not decided |
| Optional Chakai glue | experimental | Planned; depends on Chakai message types |
| Version macros, target names | experimental | Names fixed by the Foundation scheme |

Nothing is `stable` before v1.0.0.

---

## Conventions

- Symbol prefix `ryouiki_`; types `Ryouiki*`; macros `RYOUIKI_*`.
- Ownership: the app owns the `RyouikiStore` **and** the `RyouikiRegion` array behind it (`ryouiki_init` only binds them; the array must outlive the store). Ryouiki stores only rects and ids, never widget pointers, and never allocates or frees.
- Error handling: functions return `int` status or a sentinel id (`0` = miss / none); no `errno`, no `abort`. Every rejected call leaves the store unchanged.
- Thread safety: none. A store is used from one thread (the Chakai update/view loop).
- No hidden global state and no console I/O or terminal headers; geometry and focus logic only.
- Coordinates are not clamped: out-of-range rectangles are rejected on `add` (edge overflow) and any `int` point is a valid `hit` query (see [security.md](security.md)).
- Static library only: source compatibility between tags is the only promise, no ABI promise.

---

## Decisions (M0)

- **Caller-provided storage, no hidden malloc.** `ryouiki_init(store, array, capacity)`; exhaustion returns `RYOUIKI_ERR_FULL`. A zero-initialized store has capacity 0 and is safe. Chosen because the docs ask for no hidden global state and a geometry-only core; a `create`/`destroy` API can be added later without breaking this one.
- **Id 0 is reserved** as "none / miss" for all APIs (closes that open item for M0).
- **Zero/negative sizes are rejected**, not stored as empty regions: an empty region could never be hit and would only hide bugs.
- **Edge overflow is rejected on add** (`x + w` or `y + h` > `INT_MAX`), so consumers can compute right/bottom edges in `int` safely. The largest hittable coordinate is therefore `INT_MAX - 1`.
- **Duplicate ids are rejected** instead of replaced or silently shadowed, so an id always names at most one region.
- **Retain vs clear-each-frame:** both are supported; clearing each frame is the recommended default (closes that open item for M0).
- **Registry flags (enabled/visible)** from [overview.md](overview.md) are not part of M0: the sketched `ryouiki_add` signature has no flags parameter. Recorded as an open item.

---

## Compatibility

| Ryouiki | Chakai (optional glue only) |
|---------|-----------------------------|
| v0.1.0 (M0) | none: the glue does not exist yet; planned: >= v0.1.0 (M0), `main` until the first Chakai tag exists |

The core has no upstream. See CHANGELOG.md for per-release notes.

---

## Open items

- Debug overlay drawn with Irodori: not a dependency; whether/how it is offered (separate optional target?) is undecided.
- Which Chakai message types the glue translates, and whether v0.1.0 (M0) of Chakai provides them: `TBD`.
- Exact name/location of the optional glue header and source.
- Whether `RyouikiStore` becomes an opaque type with `ryouiki_create`/`ryouiki_destroy` (optional malloc convenience) next to caller-provided storage.
- Enabled/visible flags on regions (overview lists them; the M0 `ryouiki_add` signature has none), and whether disabled regions are skipped by `ryouiki_hit`.
- Whether `ryouiki_add` should offer a replace/update mode for an existing id instead of `remove` + `add` (which moves the region to the top).
- `ryouiki_focus_prev` and blur/focus signalling (callbacks vs msgs) are not in the API sketch.
- Shape of Ryouiki's own mouse event struct (position, button, move/click).
- Hit test is a linear scan (O(count)); fine for UI-sized stores, revisit if profiling says otherwise.
