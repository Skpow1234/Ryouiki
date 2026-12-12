# Ryouiki - Architecture

## Suggested layout

```text
ryouiki/
  include/ryouiki/ryouiki.h
  src/
    ryouiki_registry.c
    ryouiki_focus.c
    ryouiki_hit.c
    ryouiki_chakai.c          # optional glue (RYOUIKI_WITH_CHAKAI)
  tests/
    hit_test.c
    focus_cycle.c
    mouse_path.c
  examples/focus_two_widgets.c
  cmake/Dependencies.cmake    # only Chakai, only when RYOUIKI_WITH_CHAKAI=ON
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
