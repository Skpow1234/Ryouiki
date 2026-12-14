# Ryouiki - Relations

## Requires

| Dependency | Kind | Min version | Linked in | Used for |
|------------|------|-------------|-----------|----------|
| none (core) | - | - | core | Pure geometry and focus logic; Ryouiki defines its own rect, id and event structs |
| Chakai | optional | v0.1.0 (M0) | optional target `ryouiki_chakai` (option `RYOUIKI_WITH_CHAKAI`, default OFF) | Routing key/mouse msgs to the focused region and translating Chakai message types |

This table is the only place dependencies are stated authoritatively; other docs
point here. The core target `ryouiki` builds and unit-tests with nothing fetched.

**Requires (v0.3.0 / M2): none** (unchanged since v0.1.0 / M0). Focus and the mouse path use no key,
mouse or terminal types from any other package: Ryouiki has its own mouse event struct, and the
examples map keys and clicks with their own tiny enums/structs. Translating upstream mouse messages
is deferred (see [milestones.md](milestones.md#m2--mouse-path-release-v030)). Only the core exists at this tag: no `RYOUIKI_WITH_CHAKAI`
option, no `cmake/Dependencies.cmake` and no `ryouiki_chakai` target yet; they arrive later as an
optional addition.

---

## Layering rules

| Core `ryouiki` may use | Optional `ryouiki_chakai` may also use | Must not (anywhere) |
|------------------------|----------------------------------------|---------------------|
| C standard library only; own rect/id/event structs | Chakai message types (tag pinned via `CHAKAI_TAG`) | Kuchi; raw console; Irodori; Ishidatami; Toi |

- Chakai message types never appear in the core headers; they live only in the optional glue target.
- Ryouiki does not require Ishidatami. Apps/Toi register Ishidatami regions into Ryouiki (informational).
- A debug overlay drawn with Irodori is not a dependency; it is recorded as an open item in [contract.md](contract.md#open-items).

---

## Place in the stack

```text
 consumers (informational, not a promise)
   apps / Toi  (register Ishidatami regions into Ryouiki)
           │
        Ryouiki   ← you are here (core: no upstream)
           ┆
           ┆  optional glue target `ryouiki_chakai`
           ▼  (RYOUIKI_WITH_CHAKAI=ON, default OFF)
    Chakai   (upstream, optional: message routing)
```

---

## Relation to other packages

Consumer rows are informational, not a promise.

| Package | Relationship |
|---------|----------------|
| **Chakai** | Upstream, optional: `ryouiki_chakai` routes msgs using focus/hit. The core does not need it |
| **Ishidatami** | Informational: apps/Toi register one region per interactive stone; Ishidatami does not link Ryouiki |
| **Toi** | Informational: fields as regions |
| **Kuchi** | None: may emit mouse events upward through Chakai; Ryouiki does not call it |
| **Todomari** | Informational: optional animated focus cue later |
