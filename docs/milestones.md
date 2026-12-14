# Ryouiki - Milestones

## Milestones

| Milestone | Release tag | Requires (upstream) |
|-----------|-------------|---------------------|
| M0 - Registry + hit | v0.1.0 | none |
| M1 - Focus cycle | v0.2.0 | none |
| M2 - Mouse path | v0.3.0 (core part done; Chakai glue and Windows Terminal check deferred) | none (core); optional `ryouiki_chakai` uses Chakai >= v0.1.0 |
| M3 - Region API for form fields | v0.4.0 | none |

### M0 — Registry + hit (release: v0.1.0)
**Goal:** Register rectangles with stable IDs and hit-test points against them.
**Deliverables:**
- [x] Add/clear rectangles (plus `remove`; caller-provided storage, stable ids)
- [x] Hit test unit tests
- [x] Overlap policy documented (later registration is on top; see [contract.md](contract.md#semantics))

**Verify:** `ctest -L unit` passes (hit tests, including z-order by registration).
**Requires:** none.
**Verified:** in Podman (gcc 15) with Debug `-Werror`, Release `-Werror` and ASan+UBSan: all 69 unit
cases plus the `hit_table` example run pass (see [development.md](development.md#verified-m0)). **Not
verified locally:** native Windows / MSVC (covered only by the CI `windows-msvc` job), other compilers
(clang) and 32-bit targets.

### M1 — Focus cycle (release: v0.2.0)
**Goal:** Keyboard focus moves between regions without a mouse.
**Deliverables:**
- [x] set/next/prev focus (registration order, wrap-around; see [contract.md](contract.md#focus-semantics-m1))
- [x] Example: list + input tab cycle without mouse (`examples/focus_two_widgets.c`, scripted Tab / Shift+Tab, headless)
- [x] Blur/focus signaled to widgets (one optional callback per store: BLUR(old) then GAIN(new), none when focus is unchanged)

**Verify:** `ctest -L unit` passes (focus cycle); `examples/focus_two_widgets.c` tabs between two regions with the mouse disabled.
**Requires:** none.
**Verified:** in Podman (gcc 15) with Debug `-Werror`, Release `-Werror` and ASan+UBSan: all 122 CTest
entries pass (the 70 from M0, 51 new focus unit cases including a fixed-seed randomized test against
a brute-force model, and the `focus_two_widgets` example run; see [development.md](development.md#verified-m1)).
**Not verified locally:** native Windows / MSVC (covered only by the CI `windows-msvc` job), other
compilers (clang) and 32-bit targets. The example is a scripted simulation: no real keyboard or
terminal was involved (a real-terminal Tab check belongs to the optional Chakai glue, M2).

### M2 — Mouse path (release: v0.3.0)
**Goal:** Clicks and mouse moves resolve to regions and can move focus, with a graceful no-op when mouse is unavailable.
**Deliverables:**
- [ ] Chakai mouse move/click msgs (when Kuchi supports them) - the core takes Ryouiki's own mouse event struct; translating Chakai msgs lives in the optional `ryouiki_chakai` target. **Deferred:** Chakai v0.3.0 has no mouse messages and Kuchi has no mouse events, so there is nothing to translate yet. Only the core half is done: Ryouiki's own `RyouikiMouseEvent` struct and `ryouiki_mouse_event` exist (see the item below); the `ryouiki_chakai` translation target stays unimplemented until Kuchi/Chakai expose mouse events
- [ ] Click-to-focus on Windows Terminal - **not verified:** the click-to-focus logic is implemented and unit/example tested headlessly (`ryouiki_focus_at`, `ryouiki_mouse_event`, `examples/click_to_focus.c`), but a real click in Windows Terminal cannot be checked here (needs a real terminal feeding mouse events, i.e. the deferred glue)
- [x] Graceful no-op when mouse unavailable (store-level mouse-enabled flag, default on: while off, `ryouiki_mouse_event` returns "not handled" and never changes focus; keyboard focus is unaffected)
- [x] Core mouse path with Ryouiki's own structs: `RyouikiMouseEvent` (move/press/release, button, col/row, modifiers), `ryouiki_focus_at(store, col, row)`, `ryouiki_mouse_event` (a primary-button press moves focus to the hit region through the same BLUR(old) then GAIN(new) handler as keyboard focus), plus `ryouiki_set_skip`: a skipped region is not user-focusable by any path (Tab passes over it, `ryouiki_set_focus` refuses it with `RYOUIKI_ERR_SKIPPED`, a click falls through to the next focusable region below; see [contract.md](contract.md#mouse-semantics-m2))

**Verify:** `ctest -L unit` passes (mouse path with Ryouiki's own structs); click-to-focus checked manually on Windows Terminal via the `integration` example (not done: see the unchecked items).
**Requires:** none for the core. Optional `ryouiki_chakai` requires Chakai >= v0.1.0 (see [relations.md#requires](relations.md#requires)).
**Verified (core part only):** in Podman (gcc 15) with Debug `-Werror`, Release `-Werror` and ASan+UBSan: all 184
CTest entries pass (the 122 from M0/M1, 61 new unit cases in `mouse_focus_at`, `mouse_event`,
`mouse_skip`, `mouse_enabled`, `mouse_signal`, `focus_skip`, and the `click_to_focus` example run; see
[development.md](development.md#verified-m2)). Mutating the skip fall-through and the keyboard skip check each made unit tests fail.
**Not verified locally:** native Windows / MSVC (CI `windows-msvc` job only), clang, 32-bit, any real
terminal or real mouse. The example is a scripted simulation with Ryouiki's own event struct.

### M3 — Region API for form fields (release: v0.4.0)
**Goal:** The region API is suitable for registering form fields and documenting a keymap + click map.
**Deliverables:**
- [ ] Form fields register regions
- [ ] Snapshot/docs for keymap + click map

**Verify:** a documented example registers several form-field regions; `ctest -L unit` still passes.
**Requires:** none.

---

## Suggested start

Guidance, not a requirement: start Ryouiki when focus handling pain appears in
Ishidatami/Toi work. Ryouiki does not require Ishidatami; apps/Toi register
Ishidatami regions into Ryouiki, and widgets can hard-code focus order until then.

---

## Success metrics

1. Tab focus works with mouse disabled.
2. Hit tests are fully unit-tested without a tty.
3. Ishidatami demos can compile with Ryouiki off.
4. No console headers in Ryouiki.

Features beyond M3: see [roadmap.md](roadmap.md).
