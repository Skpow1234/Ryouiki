/* Region registry: init, clear, add, remove, count, get (focus-aware: a removed or cleared
   focused region moves/resets focus through ryouiki_internal_focus_to). */
#include <limits.h>
#include <string.h>

#include "ryouiki/ryouiki.h"
#include "ryouiki_internal.h"

/* Index of the region with `id`, or `count` when absent. */
size_t ryouiki_internal_find(const RyouikiStore *s, RyouikiId id)
{
    size_t i;
    for (i = 0; i < s->count; i++) {
        if (s->regions[i].id == id) {
            return i;
        }
    }
    return s->count;
}

int ryouiki_init(RyouikiStore *s, RyouikiRegion *storage, size_t capacity)
{
    if (s == NULL || (storage == NULL && capacity > 0)) {
        return RYOUIKI_ERR_INVALID;
    }
    s->regions = storage;
    s->capacity = capacity;
    s->count = 0;
    s->focus = RYOUIKI_ID_NONE;
    s->on_focus = NULL;
    s->on_focus_user = NULL;
    s->in_handler = 0;
    s->mouse_off = 0;
    return RYOUIKI_OK;
}

void ryouiki_clear(RyouikiStore *s)
{
    if (s != NULL && !s->in_handler) {
        s->count = 0;
        ryouiki_internal_focus_to(s, RYOUIKI_ID_NONE);
    }
}

int ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h)
{
    RyouikiRegion *r;

    if (s == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    if (s->in_handler) {
        return RYOUIKI_ERR_BUSY;
    }
    if (id == RYOUIKI_ID_NONE || w <= 0 || h <= 0) {
        return RYOUIKI_ERR_INVALID;
    }
    /* w, h > 0: the sum overflows exactly when w > INT_MAX - x (x >= 0 case);
       for x < 0 the sum cannot exceed INT_MAX. Written without overflow. */
    if ((x > 0 && w > INT_MAX - x) || (y > 0 && h > INT_MAX - y)) {
        return RYOUIKI_ERR_INVALID;
    }
    if (ryouiki_internal_find(s, id) != s->count) {
        return RYOUIKI_ERR_DUPLICATE;
    }
    if (s->count >= s->capacity || s->regions == NULL) {
        return RYOUIKI_ERR_FULL;
    }
    r = &s->regions[s->count];
    r->id = id;
    r->x = x;
    r->y = y;
    r->w = w;
    r->h = h;
    r->skip = 0;
    s->count++;
    return RYOUIKI_OK;
}

int ryouiki_remove(RyouikiStore *s, RyouikiId id)
{
    size_t i;

    if (s == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    if (s->in_handler) {
        return RYOUIKI_ERR_BUSY;
    }
    i = ryouiki_internal_find(s, id);
    if (i == s->count) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    memmove(&s->regions[i], &s->regions[i + 1], (s->count - i - 1) * sizeof s->regions[0]);
    s->count--;
    if (s->focus == id) {
        /* focus moves to the region that followed (wrap to the first), or none */
        RyouikiId next = s->count == 0 ? RYOUIKI_ID_NONE : s->regions[i < s->count ? i : 0].id;
        ryouiki_internal_focus_to(s, next);
    }
    return RYOUIKI_OK;
}

size_t ryouiki_count(const RyouikiStore *s)
{
    return s != NULL ? s->count : 0;
}

int ryouiki_get(const RyouikiStore *s, RyouikiId id, RyouikiRegion *out)
{
    size_t i;

    if (s == NULL || out == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    i = ryouiki_internal_find(s, id);
    if (i == s->count) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    *out = s->regions[i];
    return RYOUIKI_OK;
}
