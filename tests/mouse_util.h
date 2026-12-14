/* Test helper for the mouse-path tests: build events, brute-force reference. */
#ifndef RYOUIKI_MOUSE_UTIL_H
#define RYOUIKI_MOUSE_UTIL_H

#include "focus_log.h"

static inline RyouikiMouseEvent mouse_ev(RyouikiMouseKind kind, RyouikiMouseButton button,
                                         int col, int row)
{
    RyouikiMouseEvent e;
    e.kind = kind;
    e.button = button;
    e.col = col;
    e.row = row;
    e.mods = 0;
    return e;
}

/* Primary-button press, the only event that moves focus. */
static inline RyouikiMouseEvent click_at(int col, int row)
{
    return mouse_ev(RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_PRIMARY, col, row);
}

/* Two overlapping boxes: 1 = [0,10) x [0,5) (below), 2 = [4,8) x [1,3) (on top). */
static inline void add_overlap(RyouikiStore *s)
{
    ryouiki_add(s, 1, 0, 0, 10, 5);
    ryouiki_add(s, 2, 4, 1, 4, 2);
}

#endif /* RYOUIKI_MOUSE_UTIL_H */
