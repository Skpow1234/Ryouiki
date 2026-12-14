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
    if (id != RYOUIKI_ID_NONE && ryouiki_internal_find(s, id) == s->count) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    ryouiki_internal_focus_to(s, id);
    return RYOUIKI_OK;
}

/* Shared by next (step = +1) and prev (step = -1). */
static RyouikiId focus_step(RyouikiStore *s, int forward)
{
    size_t i;

    if (s == NULL) {
        return RYOUIKI_ID_NONE;
    }
    if (s->in_handler || s->count == 0) {
        return s->focus;
    }
    i = s->focus == RYOUIKI_ID_NONE ? s->count : ryouiki_internal_find(s, s->focus);
    if (i == s->count) {
        /* nothing focused: next starts at the first, prev at the last */
        i = forward ? 0 : s->count - 1;
    } else if (forward) {
        i = (i + 1) % s->count;
    } else {
        i = (i + s->count - 1) % s->count;
    }
    ryouiki_internal_focus_to(s, s->regions[i].id);
    return s->focus;
}

RyouikiId ryouiki_focus_next(RyouikiStore *s)
{
    return focus_step(s, 1);
}

RyouikiId ryouiki_focus_prev(RyouikiStore *s)
{
    return focus_step(s, 0);
}
