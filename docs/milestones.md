# Ryouiki - Milestones

## Milestones

| Milestone | Release tag | Requires (upstream) |
|-----------|-------------|---------------------|
| M0 - Registry + hit | v0.1.0 | none |
| M1 - Focus cycle | v0.2.0 | none |
| M2 - Mouse path | v0.3.0 | none (core); optional `ryouiki_chakai` uses Chakai >= v0.1.0 |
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
- [ ] Chakai mouse move/click msgs (when Kuchi supports them) - the core takes Ryouiki's own mouse event struct; translating Chakai msgs lives in the optional `ryouiki_chakai` target
- [ ] Click-to-focus on Windows Terminal
- [ ] Graceful no-op when mouse unavailable

**Verify:** `ctest -L unit` passes (mouse path with Ryouiki's own structs); click-to-focus checked manually on Windows Terminal via the `integration` example.
**Requires:** none for the core. Optional `ryouiki_chakai` requires Chakai >= v0.1.0 (see [relations.md#requires](relations.md#requires)).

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
