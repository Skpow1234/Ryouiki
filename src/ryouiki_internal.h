/* Internal helpers shared by the Ryouiki sources. Not installed, not public. */
#ifndef RYOUIKI_INTERNAL_H
#define RYOUIKI_INTERNAL_H

#include "ryouiki/ryouiki.h"

/* Index of the region with `id`, or `s->count` when absent. */
size_t ryouiki_internal_find(const RyouikiStore *s, RyouikiId id);

/* Set the focus to `to` (0 = none; the caller guarantees it is live) and
   report the change: handler BLUR(old) if old != 0, then GAIN(to) if to != 0.
   No-op when `to` equals the current focus. The store is fully updated before
   the handler is called, and flagged busy while it runs. */
void ryouiki_internal_focus_to(RyouikiStore *s, RyouikiId to);

#endif /* RYOUIKI_INTERNAL_H */
