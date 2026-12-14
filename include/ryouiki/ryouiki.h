/* Ryouiki - region registry, hit testing and keyboard focus cycle.
   Pure geometry and focus logic: no I/O, no threads, no hidden allocation, no global state,
   no Chakai/Kuchi/terminal types. Storage is provided by the caller.
   See docs/contract.md for the full contract (decisions, error conventions). */
#ifndef RYOUIKI_H
#define RYOUIKI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Keep in sync with project(Ryouiki VERSION ...) in CMakeLists.txt
   (checked by the `version` unit test). */
#define RYOUIKI_VERSION_MAJOR 0
#define RYOUIKI_VERSION_MINOR 2
#define RYOUIKI_VERSION_PATCH 0

/* Return codes (functions that can reject their input). */
#define RYOUIKI_OK 0
#define RYOUIKI_ERR_INVALID (-1)   /* NULL argument, id 0, w/h <= 0, edge overflow */
#define RYOUIKI_ERR_FULL (-2)      /* the caller-provided storage is exhausted */
#define RYOUIKI_ERR_DUPLICATE (-3) /* the id is already registered */
#define RYOUIKI_ERR_NOT_FOUND (-4) /* no region with that id */
#define RYOUIKI_ERR_BUSY (-5)      /* a mutating call came from inside a focus handler */

/* Region identifier, chosen by the app (enum/constants). 0 is reserved and
   means "none / miss"; it can never be registered. */
typedef uint32_t RyouikiId;
#define RYOUIKI_ID_NONE ((RyouikiId)0)

/* One registered rectangle. Covers columns [x, x + w) and rows [y, y + h)
   (half-open: the left/top edge is inside, the right/bottom edge is outside).
   Invariants for every stored region: id != 0, w > 0, h > 0, and x + w and
   y + h are representable as int (no overflow). */
typedef struct {
    RyouikiId id;
    int x;
    int y;
    int w;
    int h;
} RyouikiRegion;

/* Focus transitions are reported to an optional handler (see
   ryouiki_set_focus_handler). `event` says what happened to region `id`. */
typedef enum {
    RYOUIKI_FOCUS_BLUR = 0, /* `id` lost focus */
    RYOUIKI_FOCUS_GAIN = 1  /* `id` received focus */
} RyouikiFocusEvent;

typedef void (*RyouikiFocusFn)(void *user, RyouikiFocusEvent event, RyouikiId id);

/* The registry. The app owns it and the region storage behind it; Ryouiki
   never allocates and never frees. Treat the fields as private: always go
   through the functions below. A zero-initialized store is valid but has
   capacity 0 (every add reports RYOUIKI_ERR_FULL), no focus and no handler.
   Registration order is z-order (later registration is on top) and also the
   focus (Tab) order. */
typedef struct RyouikiStore {
    RyouikiRegion *regions; /* caller-provided array, `capacity` elements */
    size_t capacity;
    size_t count; /* regions[0..count) are live, in registration order */
    RyouikiId focus;            /* focused id, or RYOUIKI_ID_NONE; always live */
    RyouikiFocusFn on_focus;    /* optional handler, NULL = none */
    void *on_focus_user;        /* passed back to the handler */
    int in_handler;             /* non-zero while the handler runs */
} RyouikiStore;

/* Bind `s` to caller-provided storage of `capacity` regions (the array must
   outlive the store) and start empty. `storage` may be NULL only when
   `capacity` is 0. Resets everything else: no focus, no handler. Returns
   RYOUIKI_OK, or RYOUIKI_ERR_INVALID (store untouched) if `s` is NULL or
   storage is NULL with capacity > 0. Never call it from a focus handler. */
int ryouiki_init(RyouikiStore *s, RyouikiRegion *storage, size_t capacity);

/* Remove every region (O(1)); the storage binding, capacity and handler are
   kept. Focus is reset to none; if a region was focused, the handler gets
   BLUR for it. NULL is a no-op, and so is a call from inside a focus
   handler. */
void ryouiki_clear(RyouikiStore *s);

/* Register a rectangle on top of all existing ones (and last in focus order).
   Checks, in this order:
   RYOUIKI_ERR_INVALID  if `s` is NULL;
   RYOUIKI_ERR_BUSY     if called from inside a focus handler;
   RYOUIKI_ERR_INVALID  if `id` is 0, `w` <= 0, `h` <= 0, or x + w / y + h do
                        not fit in int;
   RYOUIKI_ERR_DUPLICATE if `id` is already registered;
   RYOUIKI_ERR_FULL     if the storage is exhausted.
   On any error the store is left unchanged. Returns RYOUIKI_OK on success.
   Adding never changes focus. */
int ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h);

/* Remove the region with `id`. The relative order (z-order and focus order)
   of the remaining regions is preserved. If `id` was focused, focus moves to
   the region that followed it in focus order (the first region if it was
   last; none if the store is now empty): the handler gets BLUR(id), then
   GAIN(successor). Returns RYOUIKI_OK, RYOUIKI_ERR_NOT_FOUND (unknown id,
   including 0), RYOUIKI_ERR_INVALID (`s` is NULL) or RYOUIKI_ERR_BUSY. */
int ryouiki_remove(RyouikiStore *s, RyouikiId id);

/* Number of live regions (0 for NULL). */
size_t ryouiki_count(const RyouikiStore *s);

/* Copy the region with `id` into `*out`. Returns RYOUIKI_OK,
   RYOUIKI_ERR_NOT_FOUND, or RYOUIKI_ERR_INVALID if `s` or `out` is NULL. */
int ryouiki_get(const RyouikiStore *s, RyouikiId id, RyouikiRegion *out);

/* Topmost region containing the point (col, row), i.e. the most recently
   registered one among overlapping regions. Returns RYOUIKI_ID_NONE (0) on
   a miss, an empty store or a NULL store. Any int point is accepted; there is
   no clamping and no overflow. O(count). */
RyouikiId ryouiki_hit(const RyouikiStore *s, int col, int row);

/* ---- Focus (M1) --------------------------------------------------------
   One region (or none) has keyboard focus. Initially none. Focus order is
   registration order, which stays stable across add/remove. Next/prev wrap
   around. Focus changes are reported to the optional handler: for a change
   from `old` to `new` (different ids) the handler is called, in this order,
   BLUR(old) if old != 0, then GAIN(new) if new != 0 (0, 1 or 2 calls). A
   request that does not change focus makes no calls. The store is already
   fully updated when the handler runs (ryouiki_focus() returns `new`), and
   the handler may query the store but must not mutate it: add, remove,
   set_focus, focus_next/prev, set_focus_handler return RYOUIKI_ERR_BUSY (or
   the unchanged focus id), clear does nothing. No allocation, no globals. */

/* Install `fn` (NULL removes it); `user` is passed back unchanged. Does not
   call the handler. Returns RYOUIKI_OK, RYOUIKI_ERR_INVALID (`s` is NULL) or
   RYOUIKI_ERR_BUSY. */
int ryouiki_set_focus_handler(RyouikiStore *s, RyouikiFocusFn fn, void *user);

/* Focused region id, or RYOUIKI_ID_NONE (0) for none, an unfocused store and
   a NULL store. */
RyouikiId ryouiki_focus(const RyouikiStore *s);

/* Focus region `id`; id 0 (RYOUIKI_ID_NONE) removes focus. Focusing the
   region that is already focused (or blurring when nothing is focused) is
   RYOUIKI_OK with no handler calls. Returns RYOUIKI_OK,
   RYOUIKI_ERR_INVALID (`s` is NULL), RYOUIKI_ERR_BUSY or
   RYOUIKI_ERR_NOT_FOUND (id not registered); on error nothing changes. */
int ryouiki_set_focus(RyouikiStore *s, RyouikiId id);

/* Move focus to the next region in focus order, wrapping from the last to the
   first. With no focus, the first region is focused. Returns the newly
   focused id; RYOUIKI_ID_NONE for an empty or NULL store. With a single
   region the same id is returned and no handler call is made. From inside a
   handler nothing changes and the current focus is returned. */
RyouikiId ryouiki_focus_next(RyouikiStore *s);

/* Same as ryouiki_focus_next in the other direction: wraps from the first to
   the last; with no focus the last region is focused. */
RyouikiId ryouiki_focus_prev(RyouikiStore *s);

#ifdef __cplusplus
}
#endif

#endif /* RYOUIKI_H */
