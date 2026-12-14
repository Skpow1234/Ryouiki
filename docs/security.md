# Ryouiki - Security notes

## Security notes

- Coordinates are never trusted: `ryouiki_add` rejects non-positive sizes and rectangles whose
  `x + w` / `y + h` would overflow `int`, and `ryouiki_hit` accepts any `int` point (including
  `INT_MIN`/`INT_MAX` from a broken terminal) without overflow or clamping; absurd points
  simply miss. The mouse path (v0.3.0) uses the same rule: `ryouiki_focus_at` and
  `ryouiki_mouse_event` take any `int` point, never clamp and never overflow (tested at
  `INT_MIN`/`INT_MAX`); an absurd point simply finds no region and leaves focus unchanged. Unknown
  event kind/button values are "not handled". An app that does not trust its pointer source can
  turn the mouse path off with `ryouiki_set_mouse_enabled(store, 0)`.
- No hidden allocation: the caller sizes the storage; exhaustion is an error code
  (`RYOUIKI_ERR_FULL`), never an out-of-bounds write.
- Do not treat hit IDs from the wire as authoritative without a local registry check
  (`ryouiki_get` answers "is this id registered, and where").
- Verified with AddressSanitizer + UndefinedBehaviorSanitizer on the unit tests (Linux, gcc 15).
