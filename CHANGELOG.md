# Changelog

All notable changes to Ryouiki are recorded here. Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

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
