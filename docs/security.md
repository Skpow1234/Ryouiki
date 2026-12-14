# Ryouiki - Security notes

## Security notes

- Coordinates are never trusted: `ryouiki_add` rejects non-positive sizes and rectangles whose
  `x + w` / `y + h` would overflow `int`, and `ryouiki_hit` accepts any `int` point (including
  `INT_MIN`/`INT_MAX` from a broken terminal) without overflow or clamping; absurd points
  simply miss. Mouse-specific sanity limits arrive with the mouse path (M2).
- No hidden allocation: the caller sizes the storage; exhaustion is an error code
  (`RYOUIKI_ERR_FULL`), never an out-of-bounds write.
- Do not treat hit IDs from the wire as authoritative without a local registry check
  (`ryouiki_get` answers "is this id registered, and where").
- Verified with AddressSanitizer + UndefinedBehaviorSanitizer on the unit tests (Linux, gcc 15).
