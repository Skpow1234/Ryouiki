# Changelog

All notable changes to Ryouiki are recorded here. Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

## [0.3.0] - 2026-12-14

Third code release (milestone M2 - Mouse path, core part). The core still has no dependencies.

### Added
- Ryouiki's own mouse event: `RyouikiMouseEvent` (`kind`, `button`, `col`, `row`, `mods`) with
  `RyouikiMouseKind` (`RYOUIKI_MOUSE_MOVE` / `PRESS` / `RELEASE`), `RyouikiMouseButton`
  (`RYOUIKI_BUTTON_NONE` / `PRIMARY` / `MIDDLE` / `SECONDARY`) and the `RYOUIKI_MOD_SHIFT` / `CTRL` /
  `ALT` bits; no terminal or other-package types
- `ryouiki_focus_at(store, col, row)`: focuses the topmost non-skipped region under a point (BLUR(old)
  then GAIN(new) through the existing focus handler, no calls if unchanged); returns the focused id, or
  none with focus unchanged on a miss
- `ryouiki_mouse_event(store, event)`: a primary-button press moves focus like `ryouiki_focus_at` and
  returns `RYOUIKI_MOUSE_HANDLED`; moves, releases, other buttons, misses and a disabled mouse return
  `RYOUIKI_MOUSE_NOT_HANDLED` and never change focus; NULL arguments are `RYOUIKI_ERR_INVALID`, a call from
  inside the focus handler is `RYOUIKI_ERR_BUSY`
- `ryouiki_set_skip(store, id, skip)`: a skipped region is not user-focusable by any path: keyboard
  next/prev pass over it, `ryouiki_set_focus` refuses it, and pointer focus falls through it to the next
  non-skipped region below the point (policy documented in the contract). Skipping the focused region does
  not blur it
- New status code `RYOUIKI_ERR_SKIPPED` (-6): `ryouiki_set_focus` on a skipped region (focus unchanged)
- `ryouiki_set_mouse_enabled` / `ryouiki_mouse_enabled`: store-level mouse flag, default on (also for a
  zero-initialized store); while off, `ryouiki_mouse_event` is a no-op reporting "not handled"
- Headless example `examples/click_to_focus.c` (scripted clicks, click-through label, disabled mouse), run
  as a CTest test
- 61 new unit tests (`mouse_focus_at`, `mouse_event`, `mouse_skip`, `mouse_enabled`, `mouse_signal`,
  `focus_skip`, including seeded randomized tests of `ryouiki_focus_at` and of next/prev with skip flags
  against brute-force models) plus the example run; 184 CTest entries in total

### Changed
- `RyouikiRegion` gained a trailing `int skip` field (0 after `ryouiki_add`, visible through
  `ryouiki_get`) and `RyouikiStore` gained a private `mouse_off` field. Source compatible when regions are
  created through `ryouiki_add` and stores through `ryouiki_init`; code that fills `RyouikiRegion` by hand
  must set `skip`. No ABI promise (0.x: a minor bump may break)
- **Behavior change (keyboard):** `ryouiki_focus_next` / `ryouiki_focus_prev` now skip regions marked with
  `ryouiki_set_skip` (wrap-around included). When nothing can be focused (empty store or every region
  skipped) they return `RYOUIKI_ID_NONE` and change nothing. Stores that never call `ryouiki_set_skip`
  behave exactly as in 0.2.0. `ryouiki_set_focus` can now return `RYOUIKI_ERR_SKIPPED`
- `ryouiki_hit`, `ryouiki_add` and the removal rule (the successor gets focus even if it is skipped) are
  unchanged; `ryouiki_focus_at` is an explicit call and is not gated by the mouse flag (only
  `ryouiki_mouse_event` is)
- Version macros and `project(VERSION)` bumped to 0.3.0
- Docs: contract (mouse semantics, decisions, open items), milestones, roadmap, architecture, development,
  security, relations, README

### Not done (deferred)
- The optional `ryouiki_chakai` translation of upstream mouse messages: Chakai v0.3.0 has no mouse messages and
  Kuchi has no mouse events. The milestone item stays unchecked
- Click-to-focus on Windows Terminal: not verifiable here; the milestone item stays unchecked

## [0.2.0] - 2026-12-14

Second code release (milestone M1 - Focus cycle). The core still has no dependencies.

- Keyboard focus in the store: `ryouiki_focus`, `ryouiki_set_focus` (id 0 blurs), `ryouiki_focus_next`,
  `ryouiki_focus_prev`; focus order is registration order (stable across add/remove), next/prev wrap,
  initial focus is none, unknown id is `RYOUIKI_ERR_NOT_FOUND`, empty store returns none
- Blur/focus signaling: `ryouiki_set_focus_handler` with `RyouikiFocusFn` / `RyouikiFocusEvent`; per
  transition BLUR(old) then GAIN(new), no call when focus does not change; no allocation, no globals
- Removing the focused region moves focus to its successor (wrapping, or none if empty); `ryouiki_clear`
  resets focus to none; `ryouiki_add` never changes focus
- New status code `RYOUIKI_ERR_BUSY` (-5): mutating calls from inside the focus handler are rejected
- `RyouikiStore` gained private fields (focus, handler, user pointer, busy flag); use `ryouiki_init`
  (a zero-initialized store is still valid). Source compatible, no ABI promise
- Version macros and `project(VERSION)` bumped to 0.2.0
- 52 new tests (51 unit cases: focus_set, focus_cycle, focus_removal, focus_signal and a seeded randomized
  `property_focus` against a brute-force model; plus the example run); 122 CTest entries in total
- Headless example `examples/focus_two_widgets.c` (scripted Tab / Shift+Tab, own key enum), run as a CTest test
- Docs: contract (focus semantics, decisions, open items), architecture, milestones (M1 ticked, verification
  noted), relations (requires: none), development

## [0.1.0] - 2026-12-14

First code release (milestone M0 - Registry + hit).

- Initial documentation baseline
- CMake project `Ryouiki` 0.1.0: static library `ryouiki` (alias and exported target
  `Ryouiki::ryouiki`), option `RYOUIKI_WARNINGS_AS_ERRORS`, `RYOUIKI_BUILD_TESTS` /
  `RYOUIKI_BUILD_EXAMPLES` (ON only when top-level), install rules; the core has no dependencies
- Region registry on caller-provided storage (no hidden allocation): `ryouiki_init`,
  `ryouiki_add`, `ryouiki_remove`, `ryouiki_clear`, `ryouiki_count`, `ryouiki_get`; ids are
  app-defined and stable, id 0 is reserved, duplicates / non-positive sizes / `x + w` or `y + h`
  overflow are rejected
- Hit testing: `ryouiki_hit` returns the topmost region at a point; half-open rectangles
  `[x, x+w) x [y, y+h)`; overlap policy: later registration is on top
- Version macros `RYOUIKI_VERSION_MAJOR/MINOR/PATCH` (checked against `project(VERSION)` by a unit test)
- 69 unit tests (CTest label `unit`, one entry per case) including a seeded randomized property
  test against a brute-force reference model
- Headless example `examples/hit_table.c` (hit-test table + ASCII map), also run as a CTest test
- CI workflow: Ubuntu gcc with `-Werror` and Windows MSVC (unit tests)
- Docs: contract (API, semantics, decisions, open items), architecture layout, development
  commands, milestones (M0 ticked, verification noted), relations (requires: none), security
