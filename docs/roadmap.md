# Ryouiki - Roadmap

Backlog of features planned **beyond** the current milestones M0-M3 (see [milestones.md](milestones.md)).
Existing release tags are not renumbered; items here land in later 0.x tags or never. **Nothing in this
file is a promise**: it is a list of candidates grouped by theme, and any item can be dropped or reshaped.
Every item keeps the rules in [contract.md](contract.md): geometry and focus logic only, no terminal I/O,
no widget pointers stored, rejected calls leave the store unchanged, keyboard focus works without a mouse.

Items marked **(found in review)** were not in the original idea list; they came from reading the
contract, open items and code headers.

**Legend.** Priority: P1 = next after M3, P2 = useful, P3 = nice to have. Status: Planned = intended
and scoped, Idea = needs a decision first. "Needs" names the upstream repo and minimum tag, or `none`.
Dependencies are stated authoritatively in [relations.md#requires](relations.md#requires).

## Already shipped (not repeated below)

| Shipped | Where |
|---------|-------|
| Region registry on caller-provided storage, stable ids, add/remove/clear/get/count (v0.1.0) | [contract.md](contract.md#semantics) |
| Hit test, later registration on top, half-open rectangles (v0.1.0) | [contract.md](contract.md#semantics) |
| Focus cycle: set/next/prev in registration order, wrap-around, BLUR/GAIN handler (v0.2.0) | [contract.md](contract.md#focus-semantics-m1) |
| Mouse path core: own mouse event struct, `ryouiki_focus_at`, click-to-focus on primary press, skip flag honored by keyboard and pointer (`ryouiki_set_skip`, `RYOUIKI_ERR_SKIPPED`), mouse-enabled flag (v0.3.0) | [contract.md](contract.md#mouse-semantics-m2) |
| Brute-force-model property tests for hit, focus and focus-at-point (fixed seed) | `tests/property_hit.c`, `tests/property_focus.c`, `tests/mouse_focus_at.c` |

Planned inside M2/M3 and therefore **not** the subject of roadmap items: the optional `ryouiki_chakai`
translation of mouse msgs (deferred until Kuchi/Chakai expose mouse events), form-field regions, and the
keymap + click-map snapshot/docs. Ryouiki's own mouse event struct, click-to-focus and the graceful
no-op without mouse shipped in v0.3.0 (see above). The mouse rows below start where M2 ends.

---

## Mouse

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Hover enter / leave events | Track the region under the pointer and signal LEAVE(old) then ENTER(new) through a handler, like the focus handler; no call when the region does not change | none | P1 | Planned |
| Press / release / drag | Press captures the region, drag reports moves to it even outside its rectangle, release ends capture; builds on the M2 mouse event struct | none | P1 | Planned |
| Wheel routing | Deliver wheel deltas to the region under the pointer (or the focused one by policy), skipping disabled regions | none | P2 | Planned |
| Mouse event struct extensions | Button set (for drags), wheel delta and click count on top of the v0.3.0 struct (kind, button, col, row, mods already exist); all Ryouiki-owned, no Kuchi/Chakai types in the core | none | P2 | Idea |
| Click-to-focus policy variants (found in review) | v0.3.0 (decided) focuses on primary press, a click on empty space does not blur, and a skipped region falls through. Open: a disabled region that absorbs the click without taking focus | none | P2 | Idea |
| Chakai mouse glue extensions | Optional `ryouiki_chakai` translation of hover, drag and wheel runtime msgs into Ryouiki's events | Chakai mouse msgs (tag TBD; Chakai v0.1.0 is the glue minimum) | P2 | Idea |
| Focus msgs from the glue (found in review) | Deliver focus changes as Chakai msgs instead of the callback; the core keeps the callback (open item) | Chakai >= v0.1.0 | P3 | Idea |

## Focus order and scopes

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Explicit tab order | Per-region tab index (additive `ryouiki_set_tab_index`) overriding registration order; ties keep registration order | none | P1 | Planned |
| Skip / disabled flags | v0.3.0 added `ryouiki_set_skip` (honored by keyboard and pointer focus). Remaining: enabled/visible flags that hit test and focus both honor (open items in [contract.md](contract.md#open-items)) | none | P1 | Planned |
| Focus scopes / groups | Nested containers: Tab cycles inside the active scope, a parent scope can move between children | none | P1 | Planned |
| Focus trap for modals | A scope that keeps next/prev and hit inside itself until closed | none | P1 | Planned |
| Restore focus on close | Remember the focused id when a scope opens and return to it on close, falling back to the successor if it was removed | none | P1 | Planned |
| Directional / spatial focus | Arrow-key navigation to the nearest focusable region in a direction, from geometry only, with documented tie-breaks | none | P2 | Planned |
| Focus history stack | Bounded back-stack of focused ids for "return to previous field" behavior; caller-provided storage | none | P3 | Idea |
| Focus-change reason (found in review) | Tell the handler why focus moved (keyboard, pointer, programmatic, removal) so apps can style focus rings differently | none | P3 | Idea |
| Handler gets old and new together (found in review) | One call with both ids instead of the BLUR/GAIN pair (open item) | none | P3 | Idea |
| Keep-focus clear (found in review) | A `clear` variant that preserves focus for clear-each-frame apps, instead of save/restore around the rebuild (open item) | none | P2 | Planned |
| Geometry-sorted tab order (found in review) | Optional reading-order sort (rows, then columns) so apps need not register in visual order | none | P3 | Idea |

## Layers, hit stack and region data

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Z-layers and overlay regions | Explicit layer per region instead of registration order only; a modal layer captures hits that would reach regions below | none | P1 | Planned |
| Hit stack | Hit test returning every region under a point, topmost first, into a caller array (bubbling, debugging, tooltips) | none | P1 | Planned |
| Region metadata | User pointer or tag, kind, and cursor hint stored per region; Ryouiki never dereferences the pointer | none | P2 | Planned |
| Update region in place (found in review) | Change a region's rectangle or metadata without `remove` + `add` moving it to the top (open item) | none | P2 | Planned |
| Hit filters by kind (found in review) | Hit test with a kind mask (clickable only, drop targets only) so overlays of passive regions do not block | none | P2 | Idea |
| Bounds and containment queries (found in review) | Union of all regions, region-contains-point and focused-region rectangle helpers for placing focus rings | none | P3 | Idea |

## Reporting and layout integration

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Region reporting hooks | A way for widgets to report their region while rendering, so apps do not recompute layout; Ryouiki defines the callback/marker shape, consumers (Ishidatami, Toi) call it | none (consumers adopt: Ishidatami and Toi, tags TBD) | P1 | Idea |
| Scroll regions and clipping | A region has a visible viewport: hit counts only inside the clipped part, and children report in scrolled coordinates | none | P2 | Planned |
| Coordinate transforms | Nested origin offsets so a widget can report regions in local coordinates and the store applies the parent offsets | none | P2 | Planned |
| Dirty / changed notifications | Tell the app when the region table or focus changed since the last query, so focus rings re-render only when needed | none | P2 | Planned |
| Debug overlay (found in review) | Outline drawing of regions through Irodori; optional separate target, never a dependency of the core (open item) | Irodori (tag TBD), optional target only | P3 | Idea |

## Export, storage and scale

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Keymap and click-map export | Machine-readable form of the M3 snapshot (keymap + click map) for docs and tests | none | P2 | Idea |
| Region table serialization | Stable text dump/load of the table (ids, rectangles, layers, flags, focus) for golden tests; no I/O inside the core, caller supplies the buffer | none | P2 | Planned |
| Capacity growth policy | Optional allocator-backed store next to the caller-provided storage; the allocation stays opt-in and out of the default path | none | P3 | Idea |
| Opaque handle option | Make `RyouikiStore` opaque behind `ryouiki_create` / `ryouiki_destroy` (open item); today the struct layout is public | none | P3 | Idea |
| Incremental spatial index | Grid or quadtree for very large region sets; the linear O(count) scan stays the default and the reference model | none | P3 | Idea |

## Interaction protocols and accessibility

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Drag-and-drop source / target protocol | Regions declare themselves as sources or targets, with accept checks by kind; the store resolves the target under the drag point | none | P3 | Idea |
| Accessibility labels and order | Per-region label and a reading order for a screen-reader-friendly mode; Ryouiki stores and exposes it, an app or glue outputs it | none | P3 | Idea |

## Quality and platforms

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Thread-safety statement | State the rules explicitly (one thread per store, read-only queries on a store nobody mutates) and test what can be tested; today "none" in [contract.md](contract.md#conventions) | none | P2 | Planned |
| Fuzz / property tests against a brute-force model | Extend the fixed-seed randomized tests (hit, focus) to scopes, layers, mouse capture and clipping, plus a fuzz harness | none | P1 | Planned |
| Wider platform verification (found in review) | Native Windows (MSVC), clang, 32-bit and big-endian builds; today only the CI MSVC job and gcc 15 in Podman cover it | none | P2 | Planned |
| Performance baseline (found in review) | Benchmark hit and focus on large stores to decide when the spatial index is worth it (open item: linear scan) | none | P3 | Idea |

---

## Open questions

- Do layers replace registration order as the z-order, or only refine it (layer first, then registration order)?
- Are disabled regions invisible to hit test, or do they still absorb clicks without taking focus? (v0.3.0: `skip` regions are still hit by `ryouiki_hit` and are passed through by pointer focus, they do not absorb.)
- Do scopes live inside the store (a scope id per region) or as a separate small type over a store?
- Hover and capture state: stored in the store (like focus) or in a separate pointer-tracker type, so a store can stay read-only?
- Which side owns region reporting: a callback the widget calls, or a table the widget returns?
- Is a spatial index worth it at all for terminal-sized UIs, or does it only matter for tools with thousands of regions?
- Should serialization be text only, and who guarantees its format between tags?
- What does the accessibility mode need from Ryouiki beyond a label and an order, and who consumes it?

Features beyond M3 are only tracked here; the milestone list stays in [milestones.md](milestones.md).
