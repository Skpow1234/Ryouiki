# Ryouiki - Contract

Public surface of Ryouiki. The M0 part (region registry + hit test, v0.1.0), the M1 part
(focus cycle with blur/focus signaling, v0.2.0) and the core of the M2 part (mouse path with
Ryouiki's own mouse event struct, v0.3.0) are implemented; the Chakai glue (translation of upstream
mouse messages) is still planned. Everything may change until v1.0.0.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `include/ryouiki/ryouiki.h` | Main header: region registry, hit test, focus cycle + blur/focus handler, mouse path (own event struct, click-to-focus), version macros | experimental |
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

## API (v0.3.0: M0 registry + hit, M1 focus, M2 mouse path)

```c
typedef uint32_t RyouikiId;                 /* 0 (RYOUIKI_ID_NONE) = none / miss, reserved */
typedef struct { RyouikiId id; int x, y, w, h; int skip; } RyouikiRegion;   /* skip: new in v0.3.0, 0 on add; non-zero = not user-focusable */
typedef enum { RYOUIKI_FOCUS_BLUR = 0, RYOUIKI_FOCUS_GAIN = 1 } RyouikiFocusEvent;
typedef void (*RyouikiFocusFn)(void *user, RyouikiFocusEvent event, RyouikiId id);
typedef struct RyouikiStore { /* private: regions, capacity, count, focus, on_focus, on_focus_user, in_handler, mouse_off */ } RyouikiStore;

int       ryouiki_init(RyouikiStore *s, RyouikiRegion *storage, size_t capacity);
void      ryouiki_clear(RyouikiStore *s);
int       ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h);
int       ryouiki_remove(RyouikiStore *s, RyouikiId id);
size_t    ryouiki_count(const RyouikiStore *s);
int       ryouiki_get(const RyouikiStore *s, RyouikiId id, RyouikiRegion *out);
RyouikiId ryouiki_hit(const RyouikiStore *s, int col, int row);   /* 0 = miss */

/* M1: focus */
int       ryouiki_set_focus_handler(RyouikiStore *s, RyouikiFocusFn fn, void *user);
RyouikiId ryouiki_focus(const RyouikiStore *s);                    /* 0 = none */
int       ryouiki_set_focus(RyouikiStore *s, RyouikiId id);        /* id 0 = blur; skipped id: ERR_SKIPPED */
RyouikiId ryouiki_focus_next(RyouikiStore *s);                     /* new focus; 0 = nothing to focus */
RyouikiId ryouiki_focus_prev(RyouikiStore *s);
int       ryouiki_set_skip(RyouikiStore *s, RyouikiId id, int skip);  /* v0.3.0: not user-focusable by any path */

/* M2: mouse path (v0.3.0) */
typedef enum { RYOUIKI_MOUSE_MOVE = 0, RYOUIKI_MOUSE_PRESS = 1, RYOUIKI_MOUSE_RELEASE = 2 } RyouikiMouseKind;
typedef enum { RYOUIKI_BUTTON_NONE = 0, RYOUIKI_BUTTON_PRIMARY = 1,
               RYOUIKI_BUTTON_MIDDLE = 2, RYOUIKI_BUTTON_SECONDARY = 3 } RyouikiMouseButton;
#define RYOUIKI_MOD_SHIFT 1u    /* mods bits: informational, not used for focus */
#define RYOUIKI_MOD_CTRL  2u
#define RYOUIKI_MOD_ALT   4u
typedef struct { RyouikiMouseKind kind; RyouikiMouseButton button; int col, row; unsigned mods; } RyouikiMouseEvent;
#define RYOUIKI_MOUSE_NOT_HANDLED 0
#define RYOUIKI_MOUSE_HANDLED     1

RyouikiId ryouiki_focus_at(RyouikiStore *s, int col, int row);           /* id focused; 0 = none found, unchanged */
int       ryouiki_set_mouse_enabled(RyouikiStore *s, int enabled);       /* default on */
int       ryouiki_mouse_enabled(const RyouikiStore *s);                  /* 0 for NULL */
int       ryouiki_mouse_event(RyouikiStore *s, const RyouikiMouseEvent *ev); /* HANDLED / NOT_HANDLED / <0 */
```

Status codes: `RYOUIKI_OK` (0), `RYOUIKI_ERR_INVALID` (-1), `RYOUIKI_ERR_FULL` (-2),
`RYOUIKI_ERR_DUPLICATE` (-3), `RYOUIKI_ERR_NOT_FOUND` (-4), `RYOUIKI_ERR_BUSY` (-5, new in v0.2.0:
a mutating call came from inside a focus handler), `RYOUIKI_ERR_SKIPPED` (-6, new in v0.3.0:
`ryouiki_set_focus` on a skipped region). `ryouiki_mouse_event` returns `RYOUIKI_MOUSE_HANDLED`
(1), `RYOUIKI_MOUSE_NOT_HANDLED` (0) or one of the negative codes.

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
| Check order in `add` | `INVALID` for a NULL store, then `BUSY` (inside a focus handler), then `INVALID` (id 0, size, edge overflow), then `DUPLICATE`, then `FULL` |
| Duplicate ids | Rejected (`RYOUIKI_ERR_DUPLICATE`); the existing region is kept untouched |
| Id stability | Ids are chosen by the app and are never renamed, renumbered or recycled by Ryouiki. `remove`/`clear` do not affect other ids. A removed id may be registered again; that is a new registration and goes on top |
| `remove` | Preserves the relative order (z-order and focus order) of the remaining regions. Unknown id (including 0): `NOT_FOUND`. NULL store: `INVALID`; inside a focus handler: `BUSY`. If the focused region is removed, focus moves on (see Focus semantics). O(count) |
| `clear` | O(1). Keeps the storage binding, capacity and focus handler; resets focus to none (handler gets BLUR if something was focused). NULL and calls from inside a handler are no-ops |
| `hit` | Pure query, O(count). Accepts every `int` point (no clamping, no overflow). Miss, empty store and NULL store all return 0 |
| Retain vs rebuild | Both work: apps may `clear` and re-`add` each frame (recommended, simplest) or keep the store and `add`/`remove` incrementally |
| Determinism | No clocks, no randomness, no global state: same calls give the same results on every platform |

### Focus semantics (M1)

| Topic | Rule |
|-------|------|
| State | One focused region id or none; kept in the store. Initial state: none (also for a zero-initialized store). The focused id is always a registered region |
| Focus order | **Registration order**, the same sequence as z-order (oldest first). It is stable: `remove` keeps the order of the others, `add` appends, a removed-and-re-added id goes last. Geometry and id values never matter. There is no explicit tab index; regions marked with `ryouiki_set_skip` (v0.3.0) are passed over by the cycle (see Skip flag below). Further flags could be added as new functions without changing `ryouiki_add` |
| `set_focus(id)` | Registered, non-skipped id: focus it. `0`: blur (focus becomes none; always allowed). Unknown non-zero id: `NOT_FOUND`, nothing changes. **Skipped id: `RYOUIKI_ERR_SKIPPED`, nothing changes, no handler call** (also for the focused region after it was skipped). NULL store: `INVALID`; inside a handler: `BUSY`. Check order: NULL, busy, not found, skipped. Focusing the already focused (non-skipped) region (or blurring when unfocused) is `OK` and a no-op |
| `focus_next` / `focus_prev` | Move to the following / preceding **non-skipped** region and **wrap** (last -> first, first -> last; skipped regions are passed over, also across the wrap). With no focus, next picks the first and prev the last non-skipped region. Return the new focus id. **Nothing to focus** (empty store, NULL store, or every region skipped): return 0 (`RYOUIKI_ID_NONE`, the existing empty-store convention) and change nothing, including no handler call; if a region was focused before everything got skipped it stays focused. A single non-skipped region that is already focused stays focused (no events). From a skipped focused region, next/prev move on normally to the neighbouring non-skipped region (BLUR then GAIN as usual) |
| Skip flag | `ryouiki_set_skip(s, id, skip)` (v0.3.0): a skipped region is not user-focusable by **any** path: next/prev pass over it, `set_focus` refuses it with `SKIPPED`, pointer focus falls through it (see Mouse semantics). Not covered by the flag: `ryouiki_hit` (purely geometric), `ryouiki_get` (reports it), removal (below) and `ryouiki_clear`. **Setting skip on the region that is focused does not blur it**: no focus change, no handler call, the app decides (it can call `ryouiki_set_focus(s, 0)` or `focus_next`); until then it stays the focused id. Unknown id (including 0): `NOT_FOUND`; NULL: `INVALID`; inside a handler: `BUSY`. Any non-zero value stores 1; a new region starts at 0, a removed-and-re-added region is reset |
| Focused region removed | Focus moves to the region that followed it in focus order (the first region if it was the last), **even if that successor is skipped** (removal keeps its v0.2.0 semantics; the next Tab leaves it); to none if the store is now empty. Handler gets BLUR(removed id) then GAIN(successor). Removing any other region never changes focus |
| `clear` | Resets focus to none; BLUR(old) if something was focused. A clear-each-frame app therefore loses focus every frame: either keep the store and add/remove incrementally, or save `ryouiki_focus()` before the clear and `ryouiki_set_focus()` after re-adding (detach the handler with `ryouiki_set_focus_handler(s, NULL, NULL)` meanwhile if the BLUR/GAIN noise matters) |
| `add` | Never changes focus (the new region is not focused automatically) |
| Signaling design | **Callback, one optional handler per store**: `ryouiki_set_focus_handler(s, fn, user)`; `fn(user, event, id)` with `event` = `RYOUIKI_FOCUS_BLUR` (`id` lost focus) or `RYOUIKI_FOCUS_GAIN` (`id` received focus). Chosen over event-return because remove/clear can change focus without the caller asking, and the handler lives in the store: no globals, no allocation. A transition from `old` to `new` (different ids) makes calls in this order: BLUR(old) if `old != 0`, then GAIN(new) if `new != 0`: 0 to 2 calls. **No call at all when focus does not change** (same id, blur while unfocused, failed requests) |
| Handler rules | The store is fully updated before the handler runs (`ryouiki_focus()` already returns the new id; for `remove` the removed id is already gone from `get`). The handler may query (`focus`, `get`, `hit`, `count`) but must not mutate: `add`/`remove`/`set_focus`/`set_focus_handler` return `BUSY`, `focus_next`/`prev` return the unchanged focus, `clear` does nothing. Do not call `ryouiki_init` from a handler. Not thread-safe, like the rest |
| Hit test + focus | `hit` ignores focus and the focus cycle ignores geometry (unchanged in v0.3.0). The mouse path joins the two explicitly in `ryouiki_focus_at` (see Mouse semantics); `ryouiki_hit` itself never changed |

### Mouse semantics (M2)

| Topic | Rule |
|-------|------|
| Event struct | `RyouikiMouseEvent { kind, button, col, row, mods }`: Ryouiki's own type, no terminal or other-package types. `kind` = `RYOUIKI_MOUSE_MOVE` / `PRESS` / `RELEASE`; `button` = `RYOUIKI_BUTTON_NONE` / `PRIMARY` (normally left) / `MIDDLE` / `SECONDARY` (normally right); `col`/`row` any `int`; `mods` = `RYOUIKI_MOD_SHIFT` / `CTRL` / `ALT` bits (carried for the app, ignored by focus). A glue or the app fills the struct; the library only reads it |
| `ryouiki_focus_at(s, col, row)` | Focuses the **topmost non-skipped** region containing the point (same half-open rectangles and z-order as `hit`, newest first) using the normal focus transition (BLUR(old) then GAIN(new), no calls if it is already focused). Returns the id of the focused region, or `0` with focus unchanged on a miss, with only skipped regions under the point, for an empty/NULL store, and when called from inside a focus handler. It is an explicit call and is **not** gated by the mouse-enabled flag |
| `ryouiki_mouse_event(s, ev)` | Only a **primary-button press** can be handled: it acts like `ryouiki_focus_at(ev->col, ev->row)` and returns `RYOUIKI_MOUSE_HANDLED` (1) when a region was found, even if it was already focused. Moves, releases, other buttons, unknown kind/button values, a miss and a disabled mouse return `RYOUIKI_MOUSE_NOT_HANDLED` (0) and never touch focus (a click on empty space does **not** blur). NULL store or event: `RYOUIKI_ERR_INVALID`; inside a focus handler: `RYOUIKI_ERR_BUSY`. Check order: NULL, busy, mouse disabled, then the event. Focus changes on press (not release) |
| Skipped regions | See the Skip flag row in Focus semantics. **Pointer policy: a skipped/disabled top region falls through to the next region below the point that is not skipped; if none, focus is unchanged and the event is reported as not handled** (a skipped region never swallows a click). `ryouiki_hit` ignores the flag; `ryouiki_get` reports it in `RyouikiRegion.skip` |
| Mouse unavailable | Store-level flag, **default on** (also for a zero-initialized store; `ryouiki_init` re-enables it). `ryouiki_set_mouse_enabled(s, 0)` turns the mouse path off: `ryouiki_mouse_event` then returns `NOT_HANDLED` and never changes focus or calls the handler. Keyboard focus and `ryouiki_focus_at` are unaffected. `clear`/`add`/`remove` keep the flag. Apps set it from their own capability detection (for example when the terminal does not report mouse input). `ryouiki_mouse_enabled` reads it (0 for NULL). `ryouiki_set_mouse_enabled`: NULL: `INVALID`; inside a handler: `BUSY` |
| Hit testing | Unchanged: `ryouiki_hit` stays purely geometric (topmost region, regardless of focus, skip flag or mouse flag); it can name a skipped region that `ryouiki_focus_at` would pass through |
| Hover / drag / wheel | Not in v0.3.0: move and release events are accepted but never handled (hover, capture and wheel routing are roadmap items) |

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| Store lifecycle (`ryouiki_init`, `ryouiki_clear`, `ryouiki_add`, `ryouiki_remove`, `ryouiki_count`, `ryouiki_get`) | experimental | Implemented in v0.1.0. The public struct layout of `RyouikiStore` may become opaque before v1.0.0; do not touch its fields |
| Focus (`ryouiki_focus`, `ryouiki_set_focus`, `ryouiki_focus_next`, `ryouiki_focus_prev`, `ryouiki_set_focus_handler`, `RyouikiFocusFn`) | experimental | Implemented in v0.2.0 (M1). Handler shape and removal/clear rules may still change before v1.0.0 |
| Hit test (`ryouiki_hit`) | experimental | Implemented in v0.1.0; 0 = miss; z-order = registration order (last added wins) |
| Mouse path (`RyouikiMouseEvent`, `ryouiki_mouse_event`, `ryouiki_focus_at`, `ryouiki_set_skip`, `ryouiki_set_mouse_enabled`, `ryouiki_mouse_enabled`) | experimental | Implemented in v0.3.0 (M2 core). Press-only focus and the skip flag may change before v1.0.0 |
| Optional Chakai glue | experimental | Planned; deferred until Kuchi/Chakai expose mouse events |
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

## Decisions (M2)

- **Own mouse event struct** (closes the "shape of the mouse event" open item): `kind` + `button` + `col`/`row` + `mods`, plain C, no upstream types. Move/press/release are all representable now, so hover and drag can be added without changing the struct; wheel and click count are roadmap extensions.
- **Primary button only**; other buttons and other kinds are accepted but not handled.
- **Fall-through for skipped regions** (closes that open item): a skipped region does not swallow the click; the next focusable region below the point gets it. Chosen because overlays such as labels or decorations should be click-through for focus; "absorb without focusing" stays a possible future option (roadmap open question).
- **`ryouiki_set_skip` was added in v0.3.0** because v0.2.0 had no skip/disabled flag to fall through. It is a minimal additive function plus an `int skip` field on `RyouikiRegion` (0 on `add`, so `ryouiki_add` is unchanged). Explicit tab order and enabled/visible flags remain open.
- **The skip flag applies to every user path** (keyboard and pointer): a skipped region is never focused by next/prev, `set_focus` (refused with the new `RYOUIKI_ERR_SKIPPED`, -6, a dedicated code so apps can tell it from `NOT_FOUND`), `ryouiki_focus_at` or a click. Name kept: `ryouiki_set_skip`. Removal keeps its v0.2.0 successor rule (the successor may be skipped), `ryouiki_hit` stays geometric.
- **"Nothing to focus" from next/prev is `0`**, the same value the empty store already returned (no new code; focus unchanged, no handler call).
- **Skipping the focused region does not blur it**: the app decides; next/prev then move on normally. Avoids a surprise BLUR from a setter and keeps `ryouiki_set_skip` free of handler calls.
- **`ryouiki_focus_at` is not gated by the mouse flag**: it is an explicit call by the app (like `ryouiki_set_focus`); only `ryouiki_mouse_event`, the event path, honors `ryouiki_set_mouse_enabled`.
- **Mouse flag is inverted internally** (`mouse_off`) so a zero-initialized store has the mouse enabled; the field is private.
- **Click on empty space does not blur** (decided): not handled, focus unchanged (an app that wants blur-on-empty calls `ryouiki_set_focus(s, 0)` when `ryouiki_mouse_event` returns `NOT_HANDLED` for a primary press).
- **Focus happens on PRESS, not release** (decided): releases and moves are never handled.
- **`RyouikiRegion` and `RyouikiStore` grew one `int` each** (`skip`, `mouse_off`): source compatible (use `ryouiki_init` / `ryouiki_add`), no ABI promise. Code that builds `RyouikiRegion` values by hand must initialize `skip` too.
- **Glue deferred**: no `ryouiki_chakai` target yet; upstream mouse messages do not exist, so nothing is translated.

## Decisions (M1)

- **Focus order = registration order** (default, closes that open item): zero extra API, stable across add/remove, matches z-order so apps register widgets in the order they want Tab to visit them. Explicit tab indices were not added: they would need a new `ryouiki_set_tab_index` plus sorting rules; recorded as an open item.
- **Wrap-around** for next/prev (no "stop at the end" mode).
- **Focus is an id, not an index**, so it survives add/remove of other regions with no fix-ups.
- **Removing the focused region focuses its successor** (wrapping), not none: Tab navigation keeps working without the app handling it; an app that wants none calls `ryouiki_set_focus(s, 0)` after the removal.
- **`ryouiki_clear` resets focus** and signals BLUR; the stale id cannot linger.
- **`RyouikiStore` grew fields** (`focus`, handler, user pointer, busy flag): source compatible (use `ryouiki_init`; a zero-initialized store is still valid), no ABI promise.
- **Own key enum only in the example**: the library knows nothing about keys; Tab / Shift+Tab are mapped to `ryouiki_focus_next` / `ryouiki_focus_prev` by the app (see `examples/focus_two_widgets.c`).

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
| v0.1.0 (M0), v0.2.0 (M1), v0.3.0 (M2 core) | none: the glue does not exist yet; planned: >= v0.1.0 (M0), `main` until the first Chakai tag exists |

The core has no upstream. See CHANGELOG.md for per-release notes.

---

## Open items

- Debug overlay drawn with Irodori: not a dependency; whether/how it is offered (separate optional target?) is undecided.
- Which Chakai message types the glue translates, and whether v0.1.0 (M0) of Chakai provides them: `TBD`.
- Exact name/location of the optional glue header and source.
- Whether `RyouikiStore` becomes an opaque type with `ryouiki_create`/`ryouiki_destroy` (optional malloc convenience) next to caller-provided storage.
- Enabled/visible flags on regions (overview lists them; the M0 `ryouiki_add` signature has none), and whether disabled regions are skipped by `ryouiki_hit`.
- Explicit tab order (per-region `tab_index`) and enabled/visible flags: not yet; would be additive functions (like `ryouiki_set_tab_index`), not a change to `ryouiki_add`. `ryouiki_set_skip` exists since v0.3.0 and is honored by keyboard and pointer focus.
- Absorb option: whether a disabled region should absorb a click without taking focus instead of falling through (v0.3.0: fall-through). Also whether hit should ever ignore skipped/disabled regions (today it never does), and whether removal should prefer a non-skipped successor (today it does not).
- Whether `clear` should have a keep-focus variant for clear-each-frame apps (today: save/restore focus around the rebuild).
- Whether the handler should receive both old and new ids in one call instead of BLUR/GAIN pairs.
- Whether `ryouiki_add` should offer a replace/update mode for an existing id instead of `remove` + `add` (which moves the region to the top).
- Chakai msg based focus signalling (msg instead of callback) is for the optional glue; the core uses the callback.
- Mouse event struct extensions: wheel delta, click count, a button set for drags (roadmap); the v0.3.0 shape (kind, button, col, row, mods) is decided.
- Name and shape of the `ryouiki_chakai` mouse translation, deferred until Kuchi/Chakai expose mouse events.
- Hit test is a linear scan (O(count)); fine for UI-sized stores, revisit if profiling says otherwise.
