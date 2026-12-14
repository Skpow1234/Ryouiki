/* Ryouiki - region registry, hit testing, keyboard focus cycle and click-to-focus.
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
#define RYOUIKI_VERSION_MINOR 3
#define RYOUIKI_VERSION_PATCH 0

/* Return codes (functions that can reject their input). */
#define RYOUIKI_OK 0
#define RYOUIKI_ERR_INVALID (-1)   /* NULL argument, id 0, w/h <= 0, edge overflow */
#define RYOUIKI_ERR_FULL (-2)      /* the caller-provided storage is exhausted */
#define RYOUIKI_ERR_DUPLICATE (-3) /* the id is already registered */
#define RYOUIKI_ERR_NOT_FOUND (-4) /* no region with that id */
#define RYOUIKI_ERR_BUSY (-5)      /* a mutating call came from inside a focus handler */
#define RYOUIKI_ERR_SKIPPED (-6)   /* ryouiki_set_focus on a skipped region (see ryouiki_set_skip) */

/* Region identifier, chosen by the app (enum/constants). 0 is reserved and
   means "none / miss"; it can never be registered. */
typedef uint32_t RyouikiId;
#define RYOUIKI_ID_NONE ((RyouikiId)0)

/* One registered rectangle. Covers columns [x, x + w) and rows [y, y + h)
   (half-open: the left/top edge is inside, the right/bottom edge is outside).
   Invariants for every stored region: id != 0, w > 0, h > 0, and x + w and
   y + h are representable as int (no overflow).
   `skip` is 0 when a region is added; see ryouiki_set_skip (it is set through
   that function, not through ryouiki_add; ryouiki_get reports it). */
typedef struct {
    RyouikiId id;
    int x;
    int y;
    int w;
    int h;
    int skip; /* non-zero: not user-focusable by keyboard or pointer (v0.3.0) */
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
    int mouse_off;              /* non-zero: mouse disabled (inverted so 0 = enabled) */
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
   RYOUIKI_ERR_INVALID (`s` is NULL), RYOUIKI_ERR_BUSY,
   RYOUIKI_ERR_NOT_FOUND (id not registered) or RYOUIKI_ERR_SKIPPED (the region
   is skipped, see ryouiki_set_skip; this includes the region that is already
   focused when it was skipped afterwards); on error nothing changes. Check
   order: NULL, busy, not found, skipped. Blurring (id 0) always works. */
int ryouiki_set_focus(RyouikiStore *s, RyouikiId id);

/* Move focus to the next non-skipped region in focus order, wrapping from the
   last to the first (skipped regions are passed over, also across the wrap).
   With no focus, the first non-skipped region is focused. Returns the newly
   focused id. Nothing to focus (empty or NULL store, or every region is
   skipped): returns RYOUIKI_ID_NONE and focus is unchanged (the same
   convention as an empty store; note that the unchanged focus may then be a
   skipped region that was focused before it was skipped). With a single
   non-skipped region that is already focused the same id is returned and no
   handler call is made. From inside a handler nothing changes and the current
   focus is returned. */
RyouikiId ryouiki_focus_next(RyouikiStore *s);

/* Same as ryouiki_focus_next in the other direction: wraps from the first to
   the last; with no focus the last non-skipped region is focused. */
RyouikiId ryouiki_focus_prev(RyouikiStore *s);

/* Mark region `id` as skipped (skip != 0) or normal (skip == 0); a new region
   starts normal. A skipped region cannot be focused by the user through any
   path: ryouiki_focus_next / ryouiki_focus_prev pass over it,
   ryouiki_set_focus(id) refuses it with RYOUIKI_ERR_SKIPPED, and
   ryouiki_focus_at / ryouiki_mouse_event fall through it to the next region
   below the point. Not affected: ryouiki_hit (purely geometric), and removal
   (when the focused region is removed its successor gets focus even if the
   successor is skipped; the app can re-focus). Setting skip on the region that
   is currently focused does NOT blur it (no focus change, no handler call; the
   app decides); a later next/prev from it moves on normally. Returns
   RYOUIKI_OK, RYOUIKI_ERR_INVALID (`s` is NULL), RYOUIKI_ERR_BUSY or
   RYOUIKI_ERR_NOT_FOUND (unknown id, including 0). */
int ryouiki_set_skip(RyouikiStore *s, RyouikiId id, int skip);

/* ---- Mouse path (M2, v0.3.0) -------------------------------------------
   Ryouiki's own mouse event; the core knows no terminal or toolkit types, the
   app (or a future glue) fills it in. Only a primary-button press changes
   focus. Hit testing (ryouiki_hit) stays independent of focus and of the
   skip flag: it keeps reporting the topmost region geometrically. */

typedef enum {
    RYOUIKI_MOUSE_MOVE = 0,
    RYOUIKI_MOUSE_PRESS = 1,
    RYOUIKI_MOUSE_RELEASE = 2
} RyouikiMouseKind;

typedef enum {
    RYOUIKI_BUTTON_NONE = 0, /* no button (moves) */
    RYOUIKI_BUTTON_PRIMARY = 1, /* normally the left button */
    RYOUIKI_BUTTON_MIDDLE = 2,
    RYOUIKI_BUTTON_SECONDARY = 3 /* normally the right button */
} RyouikiMouseButton;

/* Modifier bits for RyouikiMouseEvent.mods (informational: not used for focus). */
#define RYOUIKI_MOD_SHIFT 1u
#define RYOUIKI_MOD_CTRL 2u
#define RYOUIKI_MOD_ALT 4u

typedef struct {
    RyouikiMouseKind kind;
    RyouikiMouseButton button;
    int col; /* pointer column, any int */
    int row; /* pointer row, any int */
    unsigned mods; /* RYOUIKI_MOD_* bits */
} RyouikiMouseEvent;

/* Results of ryouiki_mouse_event (negative values are RYOUIKI_ERR_* codes). */
#define RYOUIKI_MOUSE_NOT_HANDLED 0
#define RYOUIKI_MOUSE_HANDLED 1

/* Focus the topmost non-skipped region containing (col, row). Regions above it
   that are skipped are passed through (they do not swallow the point). Focus
   changes exactly like ryouiki_set_focus (BLUR(old) then GAIN(new); no calls
   if that region is already focused). Returns the id of the region found (now
   focused). Returns RYOUIKI_ID_NONE with focus unchanged on a miss, when every
   region under the point is skipped, for a NULL or empty store and when called
   from inside a focus handler. This explicit call is not gated by the mouse
   flag; only ryouiki_mouse_event is. */
RyouikiId ryouiki_focus_at(RyouikiStore *s, int col, int row);

/* Enable or disable the mouse path of this store (default: enabled, also for a
   zero-initialized store; ryouiki_init re-enables it). While disabled
   ryouiki_mouse_event reports RYOUIKI_MOUSE_NOT_HANDLED and never touches
   focus. Returns RYOUIKI_OK, RYOUIKI_ERR_INVALID (`s` is NULL) or
   RYOUIKI_ERR_BUSY. `enabled` is a boolean (any non-zero value = on). */
int ryouiki_set_mouse_enabled(RyouikiStore *s, int enabled);

/* 1 if the mouse path is enabled, 0 if disabled or `s` is NULL. */
int ryouiki_mouse_enabled(const RyouikiStore *s);

/* Feed one mouse event. Only a PRIMARY-button PRESS can be handled: it behaves
   like ryouiki_focus_at(col, row) and returns RYOUIKI_MOUSE_HANDLED when a
   region was found (even if it already had focus). Everything else (moves,
   releases, other buttons, unknown kind/button values, a miss, only skipped
   regions under the point, an empty store, a disabled mouse) returns
   RYOUIKI_MOUSE_NOT_HANDLED and leaves focus unchanged. Errors:
   RYOUIKI_ERR_INVALID (`s` or `ev` is NULL) and RYOUIKI_ERR_BUSY (called from
   inside a focus handler). Check order: NULL, busy, mouse disabled. */
int ryouiki_mouse_event(RyouikiStore *s, const RyouikiMouseEvent *ev);

#ifdef __cplusplus
}
#endif

#endif /* RYOUIKI_H */
