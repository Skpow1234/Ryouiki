/* Mouse path: focus-at-point, click-to-focus, mouse enable flag. */
#include "ryouiki/ryouiki.h"
#include "ryouiki_internal.h"

RyouikiId ryouiki_focus_at(RyouikiStore *s, int col, int row)
{
    size_t i;

    if (s == NULL || s->in_handler) {
        return RYOUIKI_ID_NONE;
    }
    /* Newest first (topmost first), same containment test as ryouiki_hit but
       passing through skipped regions. x + w and y + h cannot overflow (add
       rejects such regions). */
    for (i = s->count; i > 0; i--) {
        const RyouikiRegion *r = &s->regions[i - 1];
        if (!r->skip && col >= r->x && col < r->x + r->w && row >= r->y && row < r->y + r->h) {
            RyouikiId id = r->id;
            ryouiki_internal_focus_to(s, id);
            return id;
        }
    }
    return RYOUIKI_ID_NONE;
}

int ryouiki_set_mouse_enabled(RyouikiStore *s, int enabled)
{
    if (s == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    if (s->in_handler) {
        return RYOUIKI_ERR_BUSY;
    }
    s->mouse_off = enabled == 0;
    return RYOUIKI_OK;
}

int ryouiki_mouse_enabled(const RyouikiStore *s)
{
    return s != NULL && !s->mouse_off;
}

int ryouiki_mouse_event(RyouikiStore *s, const RyouikiMouseEvent *ev)
{
    if (s == NULL || ev == NULL) {
        return RYOUIKI_ERR_INVALID;
    }
    if (s->in_handler) {
        return RYOUIKI_ERR_BUSY;
    }
    if (s->mouse_off) {
        return RYOUIKI_MOUSE_NOT_HANDLED;
    }
    if (ev->kind != RYOUIKI_MOUSE_PRESS || ev->button != RYOUIKI_BUTTON_PRIMARY) {
        return RYOUIKI_MOUSE_NOT_HANDLED;
    }
    return ryouiki_focus_at(s, ev->col, ev->row) != RYOUIKI_ID_NONE ? RYOUIKI_MOUSE_HANDLED
                                                                       : RYOUIKI_MOUSE_NOT_HANDLED;
}
