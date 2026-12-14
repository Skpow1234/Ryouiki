/* Region registry: init, clear, add, remove, count, get. */
#include <limits.h>
#include <string.h>

#include "ryouiki/ryouiki.h"

/* Index of the region with `id`, or `count` when absent. */
static size_t find_index(const RyouikiStore *s, RyouikiId id)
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
    return RYOUIKI_OK;
}

void ryouiki_clear(RyouikiStore *s)
{
    if (s != NULL) {
        s->count = 0;
    }
}

int ryouiki_add(RyouikiStore *s, RyouikiId id, int x, int y, int w, int h)
{
    RyouikiRegion *r;

    if (s == NULL || id == RYOUIKI_ID_NONE || w <= 0 || h <= 0) {
        return RYOUIKI_ERR_INVALID;
    }
    /* w, h > 0: the sum overflows exactly when w > INT_MAX - x (x >= 0 case);
       for x < 0 the sum cannot exceed INT_MAX. Written without overflow. */
    if ((x > 0 && w > INT_MAX - x) || (y > 0 && h > INT_MAX - y)) {
        return RYOUIKI_ERR_INVALID;
    }
    if (find_index(s, id) != s->count) {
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
    s->count++;
    return RYOUIKI_OK;
}

int ryouiki_remove(RyouikiStore *s, RyouikiId id)
{
    size_t i;

    if (s == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    i = find_index(s, id);
    if (i == s->count) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    memmove(&s->regions[i], &s->regions[i + 1], (s->count - i - 1) * sizeof s->regions[0]);
    s->count--;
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
    i = find_index(s, id);
    if (i == s->count) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    *out = s->regions[i];
    return RYOUIKI_OK;
}
