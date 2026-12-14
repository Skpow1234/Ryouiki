/* Keyboard focus: set/get, next/prev (wrapping), blur/focus signaling. */
#include "ryouiki/ryouiki.h"
#include "ryouiki_internal.h"

void ryouiki_internal_focus_to(RyouikiStore *s, RyouikiId to)
{
    RyouikiId old = s->focus;

    if (old == to) {
        return;
    }
    s->focus = to;
    if (s->on_focus == NULL) {
        return;
    }
    s->in_handler = 1;
    if (old != RYOUIKI_ID_NONE) {
        s->on_focus(s->on_focus_user, RYOUIKI_FOCUS_BLUR, old);
    }
    if (to != RYOUIKI_ID_NONE) {
        s->on_focus(s->on_focus_user, RYOUIKI_FOCUS_GAIN, to);
    }
    s->in_handler = 0;
}

int ryouiki_set_focus_handler(RyouikiStore *s, RyouikiFocusFn fn, void *user)
{
    if (s == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    if (s->in_handler) {
        return RYOUIKI_ERR_BUSY;
    }
    s->on_focus = fn;
    s->on_focus_user = user;
    return RYOUIKI_OK;
}

RyouikiId ryouiki_focus(const RyouikiStore *s)
{
    return s != NULL ? s->focus : RYOUIKI_ID_NONE;
}

int ryouiki_set_focus(RyouikiStore *s, RyouikiId id)
{
    if (s == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    if (s->in_handler) {
        return RYOUIKI_ERR_BUSY;
    }
    if (id != RYOUIKI_ID_NONE) {
        size_t i = ryouiki_internal_find(s, id);
        if (i == s->count) {
            return RYOUIKI_ERR_NOT_FOUND;
        }
        if (s->regions[i].skip) {
            return RYOUIKI_ERR_SKIPPED;
        }
    }
    ryouiki_internal_focus_to(s, id);
    return RYOUIKI_OK;
}

int ryouiki_set_skip(RyouikiStore *s, RyouikiId id, int skip)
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
    /* Never touches focus: skipping the focused region does not blur it. */
    s->regions[i].skip = skip != 0;
    return RYOUIKI_OK;
}

/* Shared by next (forward) and prev. Candidates are visited in focus order
   starting after the current focus (or at the first/last region when nothing
   is focused), wrapping around; the first non-skipped one wins. The focused
   region itself is the last candidate, so a lone non-skipped region keeps
   focus (no events). Nothing to focus (empty store, every region skipped):
   focus is unchanged and RYOUIKI_ID_NONE is returned. */
static RyouikiId focus_step(RyouikiStore *s, int forward)
{
    size_t cur;
    size_t k;

    if (s == NULL) {
        return RYOUIKI_ID_NONE;
    }
    if (s->in_handler) {
        return s->focus;
    }
    if (s->count == 0) {
        return RYOUIKI_ID_NONE;
    }
    cur = s->focus == RYOUIKI_ID_NONE ? s->count : ryouiki_internal_find(s, s->focus);
    for (k = 0; k < s->count; k++) {
        size_t i;
        if (cur == s->count) {
            /* nothing focused: next starts at the first, prev at the last */
            i = forward ? k : s->count - 1 - k;
        } else if (forward) {
            i = (cur + 1 + k) % s->count;
        } else {
            i = (cur + s->count - 1 - k) % s->count;
        }
        if (!s->regions[i].skip) {
            ryouiki_internal_focus_to(s, s->regions[i].id);
            return s->focus;
        }
    }
    return RYOUIKI_ID_NONE;
}

RyouikiId ryouiki_focus_next(RyouikiStore *s)
{
    return focus_step(s, 1);
}

RyouikiId ryouiki_focus_prev(RyouikiStore *s)
{
    return focus_step(s, 0);
}
