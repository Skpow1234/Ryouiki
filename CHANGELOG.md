# Changelog

All notable changes to Ryouiki are recorded here. Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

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
