/* Feature: ryouiki_mouse_event (click-to-focus handler). */
#include "mouse_util.h"

/* 1. a primary press on a region focuses it and reports HANDLED */
TEST(primary_press_focuses)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(5, 0);
    add_row(&s, 3);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 2);
    e = click_at(0, 0);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 2. a press on empty space is NOT_HANDLED and keeps focus (no blur) */
TEST(press_on_empty_space_not_handled)
{
    T_STORE(s, 4);
    Log log;
    RyouikiMouseEvent e = click_at(3, 0);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 3);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_NOT_HANDLED);
    e = click_at(100, 100);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(log.n, 0);
}

/* 3. moves and releases never change focus, even over a region */
TEST(move_and_release_not_handled)
{
    T_STORE(s, 4);
    RyouikiMouseEvent move = mouse_ev(RYOUIKI_MOUSE_MOVE, RYOUIKI_BUTTON_NONE, 5, 0);
    RyouikiMouseEvent rel = mouse_ev(RYOUIKI_MOUSE_RELEASE, RYOUIKI_BUTTON_PRIMARY, 5, 0);
    RyouikiMouseEvent drag = mouse_ev(RYOUIKI_MOUSE_MOVE, RYOUIKI_BUTTON_PRIMARY, 5, 0);
    add_row(&s, 3);
    CHECK_INT(ryouiki_mouse_event(&s, &move), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_mouse_event(&s, &rel), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_mouse_event(&s, &drag), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 4. only the primary button counts: middle, secondary and none are ignored */
TEST(other_buttons_not_handled)
{
    T_STORE(s, 4);
    RyouikiMouseEvent mid = mouse_ev(RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_MIDDLE, 5, 0);
    RyouikiMouseEvent sec = mouse_ev(RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_SECONDARY, 5, 0);
    RyouikiMouseEvent none = mouse_ev(RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_NONE, 5, 0);
    add_row(&s, 3);
    CHECK_INT(ryouiki_mouse_event(&s, &mid), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_mouse_event(&s, &sec), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_mouse_event(&s, &none), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 5. NULL store / NULL event are INVALID and change nothing */
TEST(null_arguments_invalid)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(0, 0);
    add_row(&s, 3);
    CHECK_INT(ryouiki_mouse_event(NULL, &e), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_mouse_event(&s, NULL), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_mouse_event(NULL, NULL), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 6. out-of-range kind / button values are simply not handled (no crash) */
TEST(unknown_kind_or_button_not_handled)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(0, 0);
    add_row(&s, 3);
    e.kind = (RyouikiMouseKind)99;
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_NOT_HANDLED);
    e = click_at(0, 0);
    e.button = (RyouikiMouseButton)-5;
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 7. pressing the already-focused region is HANDLED but silent */
TEST(press_on_focused_is_handled_without_events)
{
    T_STORE(s, 4);
    Log log;
    RyouikiMouseEvent e = click_at(1, 0);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(log.n, 0);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 8. modifiers do not matter; overlapping regions: topmost gets the click */
TEST(modifiers_ignored_and_topmost_wins)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(5, 2);
    add_overlap(&s);
    e.mods = RYOUIKI_MOD_SHIFT | RYOUIKI_MOD_CTRL | RYOUIKI_MOD_ALT;
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 2);
    e = click_at(1, 1);
    e.mods = RYOUIKI_MOD_ALT;
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 9. the event is only read: the same event can be replayed and is not modified */
TEST(event_is_not_modified)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(9, 0);
    add_row(&s, 3);
    e.mods = RYOUIKI_MOD_CTRL;
    ryouiki_mouse_event(&s, &e);
    CHECK_INT(e.kind, RYOUIKI_MOUSE_PRESS);
    CHECK_INT(e.button, RYOUIKI_BUTTON_PRIMARY);
    CHECK_INT(e.col, 9);
    CHECK_INT(e.row, 0);
    CHECK_INT(e.mods, RYOUIKI_MOD_CTRL);
    CHECK_INT(ryouiki_focus(&s), 3);
}

/* 10. enum / constant values are stable */
TEST(constant_values)
{
    CHECK_INT(RYOUIKI_MOUSE_MOVE, 0);
    CHECK_INT(RYOUIKI_MOUSE_PRESS, 1);
    CHECK_INT(RYOUIKI_MOUSE_RELEASE, 2);
    CHECK_INT(RYOUIKI_BUTTON_NONE, 0);
    CHECK_INT(RYOUIKI_BUTTON_PRIMARY, 1);
    CHECK_INT(RYOUIKI_MOD_SHIFT, 1);
    CHECK_INT(RYOUIKI_MOD_CTRL, 2);
    CHECK_INT(RYOUIKI_MOD_ALT, 4);
    CHECK_INT(RYOUIKI_MOUSE_NOT_HANDLED, 0);
    CHECK_INT(RYOUIKI_MOUSE_HANDLED, 1);
}

static const TCase cases[] = {
    T_CASE(primary_press_focuses),
    T_CASE(press_on_empty_space_not_handled),
    T_CASE(move_and_release_not_handled),
    T_CASE(other_buttons_not_handled),
    T_CASE(null_arguments_invalid),
    T_CASE(unknown_kind_or_button_not_handled),
    T_CASE(press_on_focused_is_handled_without_events),
    T_CASE(modifiers_ignored_and_topmost_wins),
    T_CASE(event_is_not_modified),
    T_CASE(constant_values),
};
TEST_MAIN(cases)
