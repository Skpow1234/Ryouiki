# Ryouiki

**領域** — *region / domain*  
Focus and hit-region manager for the Chakai Stack. C17 static library.

Inspiration (ideas only, not an API clone): **BubbleZone** — mouse/focus
zones over a composed view. **Ryouiki** partitions the screen into domains:
where focus lives, and what a click hits.

---

## What we are building

A **geometry + focus** layer that:

1. Registers rectangular regions with stable IDs
2. Tracks keyboard focus order (tab / explicit)
3. Optionally hit-tests mouse coordinates → region ID
4. Helps Chakai route messages to the focused widget (via the optional `ryouiki_chakai` glue target)
5. Does **not** perform terminal I/O

Keyboard focus must work **without** mouse. Mouse is additive.

Ryouiki is an independent repo, consumable by git tag. Its core requires nothing;
see [relations.md#requires](relations.md#requires).

### In scope

| Area | Details |
|------|---------|
| Region registry | id, x, y, w, h, enabled/visible flags |
| Focus | Current id; next/prev; focus/blur callbacks or msgs |
| Hit test | Point → topmost id (z-order simple: register order) |
| Frame lifecycle | Clear/rebuild regions each view **or** retain with updates |
| Glue | Map key/mouse msgs → targeted widget msgs |

### Out of scope (early)

- Full layout engine (flex/grid)
- Pixel-perfect mouse on every terminal
- Opening Kuchi / parsing VT (Chakai/Kuchi already did)
- Cloning BubbleZone APIs
- Replacing widget-internal focus for MVP (widgets can hard-code order first)

---

## Summary

| Question | Answer |
|----------|--------|
| What is Ryouiki? | **Regions + focus + optional hit test** |
| MVP? | Registry, focus cycle, keyboard routing |
| Mouse? | Additive, later |
| Must not? | Terminal I/O |
