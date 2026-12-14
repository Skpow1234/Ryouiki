# Ryouiki - Architecture

## Suggested layout

```text
ryouiki/
  include/ryouiki/ryouiki.h
  src/
    ryouiki_registry.c        # M0 (v0.1.0): init, clear, add, remove, count, get
    ryouiki_hit.c             # M0 (v0.1.0): hit test
    ryouiki_focus.c           # planned (M1)
    ryouiki_chakai.c          # planned, optional glue (RYOUIKI_WITH_CHAKAI)
  tests/
    CMakeLists.txt            # one CTest entry per TEST(...) case, label `unit`
    test_util.h               # tiny TEST()/CHECK helpers, seeded PRNG
    registry_add.c            # M0 tests (also registry_remove.c, registry_errors.c,
    hit_test.c                #   overlap_policy.c, edge_overflow.c, property_hit.c,
    version.c                 #   version.c)
    focus_cycle.c             # planned (M1)
    mouse_path.c              # planned (M2)
  examples/
    hit_table.c               # M0: headless hit-test table + ASCII map
    focus_two_widgets.c       # planned (M1, integration)
  .github/workflows/ci.yml    # Ubuntu gcc -Werror (unit); Windows MSVC (unit)
  cmake/Dependencies.cmake    # planned: only Chakai, only when RYOUIKI_WITH_CHAKAI=ON
  docs/
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

No `tests/fakes/`: the core has no upstream, so there is nothing to fake. The glue
header name is an open item (see [contract.md](contract.md#open-items)).

---

## API sketch

```c
typedef uint32_t RyouikiId;

typedef struct RyouikiStore RyouikiStore;

void ryouiki_clear(RyouikiStore *s);
int  ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h);

RyouikiId ryouiki_focus(const RyouikiStore *s);
void ryouiki_set_focus(RyouikiStore *s, RyouikiId id);
RyouikiId ryouiki_focus_next(RyouikiStore *s);
RyouikiId ryouiki_hit(const RyouikiStore *s, int col, int row); /* 0 = miss */
```

Apps rebuild or update the store during `view` / layout pass; `update` uses
focus + hit results to dispatch.

**Implemented in v0.1.0 (M0):** `ryouiki_clear`, `ryouiki_add` and `ryouiki_hit` as sketched,
plus `ryouiki_init` / `ryouiki_remove` / `ryouiki_count` / `ryouiki_get` and the concrete
`RyouikiStore` / `RyouikiRegion` structs (the store works on caller-provided storage, so there
is no hidden allocation). The focus functions are still only a sketch (M1). The exact
signatures, semantics and decisions are in [contract.md](contract.md#api-v010--m0).

---

## Best approaches

1. **Keyboard first** — mouse never required for MVP apps.
2. **Geometry only** — hit test is rectangles; no widget type knowledge inside Ryouiki core.
3. **Stable IDs** — apps define enums/constants for regions.
4. **Clear each frame vs retain** — pick one policy and document it (clear/rebuild is simpler).
5. **Z-order simple** — last added wins on overlap until you need real layers.
6. **Optional** — Ishidatami can ship with manual focus before Ryouiki exists.
7. **Debug overlay later** — optional Irodori outline mode; keep out of core MVP (not a dependency; see [contract.md](contract.md#open-items)).
8. **Own structs** — rects, ids and mouse events are Ryouiki's own; Chakai message types appear only in the optional `ryouiki_chakai` glue.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Rebuild each view | Simple vs extra churn |
| Retain regions | Faster vs stale rect bugs |
| Mouse support | Nice on WT; flaky elsewhere — feature-flag it |
| Deep widget knowledge | Convenient routing vs layering purity |
