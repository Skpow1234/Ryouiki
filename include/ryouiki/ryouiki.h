/* Ryouiki - region registry and hit testing (focus arrives in later milestones).
   Pure geometry: no I/O, no threads, no hidden allocation, no global state,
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
#define RYOUIKI_VERSION_MINOR 1
#define RYOUIKI_VERSION_PATCH 0

/* Return codes (functions that can reject their input). */
#define RYOUIKI_OK 0
#define RYOUIKI_ERR_INVALID (-1)   /* NULL argument, id 0, w/h <= 0, edge overflow */
#define RYOUIKI_ERR_FULL (-2)      /* the caller-provided storage is exhausted */
#define RYOUIKI_ERR_DUPLICATE (-3) /* the id is already registered */
#define RYOUIKI_ERR_NOT_FOUND (-4) /* no region with that id */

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

/* The registry. The app owns it and the region storage behind it; Ryouiki
   never allocates and never frees. Treat the fields as private: always go
   through the functions below. A zero-initialized store is valid but has
   capacity 0 (every add reports RYOUIKI_ERR_FULL).
   Registration order is z-order: later registration is on top. */
typedef struct RyouikiStore {
    RyouikiRegion *regions; /* caller-provided array, `capacity` elements */
    size_t capacity;
    size_t count; /* regions[0..count) are live, in registration order */
} RyouikiStore;

/* Bind `s` to caller-provided storage of `capacity` regions (the array must
   outlive the store) and start empty. `storage` may be NULL only when
   `capacity` is 0. Returns RYOUIKI_OK, or RYOUIKI_ERR_INVALID (store
   untouched) if `s` is NULL or storage is NULL with capacity > 0. */
int ryouiki_init(RyouikiStore *s, RyouikiRegion *storage, size_t capacity);

/* Remove every region (O(1)); the storage binding and capacity are kept.
   Ids are app-defined, so nothing else changes. NULL is a no-op. */
void ryouiki_clear(RyouikiStore *s);

/* Register a rectangle on top of all existing ones. Checks, in this order:
   RYOUIKI_ERR_INVALID  if `s` is NULL, `id` is 0, `w` <= 0, `h` <= 0, or
                        x + w / y + h do not fit in int;
   RYOUIKI_ERR_DUPLICATE if `id` is already registered;
   RYOUIKI_ERR_FULL     if the storage is exhausted.
   On any error the store is left unchanged. Returns RYOUIKI_OK on success. */
int ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h);

/* Remove the region with `id`. The relative order (z-order) of the remaining
   regions is preserved. Returns RYOUIKI_OK, RYOUIKI_ERR_NOT_FOUND (unknown id,
   including 0) or RYOUIKI_ERR_INVALID (`s` is NULL). */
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

#ifdef __cplusplus
}
#endif

#endif /* RYOUIKI_H */
