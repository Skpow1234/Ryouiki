/* Feature: graceful no-op when the mouse is unavailable (store-level flag). */
#include "mouse_util.h"

/* 1. enabled by default after init */
TEST(enabled_by_default)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_mouse_enabled(&s), 1);
}

/* 2. a zero-initialized store also has the mouse enabled */
TEST(zero_initialized_store_is_enabled)
{
    RyouikiStore zero;
    memset(&zero, 0, sizeof zero);
    CHECK_INT(ryouiki_mouse_enabled(&zero), 1);
}

/* 3. disabled: a click is NOT_HANDLED, focus is unchanged, no handler calls */
TEST(disabled_click_is_noop)
{
    T_STORE(s, 4);
    Log log;
    RyouikiMouseEvent e = click_at(5, 0);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_set_mouse_enabled(&s, 0), RYOUIKI_OK);
    CHECK_INT(ryouiki_mouse_enabled(&s), 0);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 1);
    CHECK_INT(log.n, 0);
}

/* 4. re-enabling restores click-to-focus (toggle both ways, repeatedly) */
TEST(toggle_back_on)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(5, 0);
    add_row(&s, 3);
    ryouiki_set_mouse_enabled(&s, 0);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_NOT_HANDLED);
    ryouiki_set_mouse_enabled(&s, 1);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 2);
    ryouiki_set_mouse_enabled(&s, 0);
    ryouiki_set_mouse_enabled(&s, 0);
    CHECK_INT(ryouiki_mouse_enabled(&s), 0);
    ryouiki_set_mouse_enabled(&s, 5); /* any non-zero value means on */
    CHECK_INT(ryouiki_mouse_enabled(&s), 1);
}

/* 5. NULL arguments */
TEST(null_arguments)
{
    RyouikiMouseEvent e = click_at(0, 0);
    CHECK_INT(ryouiki_set_mouse_enabled(NULL, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_set_mouse_enabled(NULL, 0), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_mouse_enabled(NULL), 0);
    CHECK_INT(ryouiki_mouse_event(NULL, &e), RYOUIKI_ERR_INVALID);
}

/* 6. keyboard focus and explicit focus_at work whatever the flag says */
TEST(keyboard_and_focus_at_unaffected)
{
    T_STORE(s, 4);
    add_row(&s, 3);
    ryouiki_set_mouse_enabled(&s, 0);
    CHECK_INT(ryouiki_focus_next(&s), 1);
    CHECK_INT(ryouiki_focus_next(&s), 2);
    CHECK_INT(ryouiki_set_focus(&s, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus_at(&s, 0, 0), 1); /* explicit call, not gated */
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 7. clear/add/remove keep the flag; init resets it to enabled */
TEST(flag_survives_clear_and_reset_by_init)
{
    RyouikiRegion mem[3];
    RyouikiStore s;
    ryouiki_init(&s, mem, 3);
    ryouiki_set_mouse_enabled(&s, 0);
    ryouiki_add(&s, 1, 0, 0, 2, 2);
    ryouiki_remove(&s, 1);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_mouse_enabled(&s), 0);
    ryouiki_init(&s, mem, 3);
    CHECK_INT(ryouiki_mouse_enabled(&s), 1);
}

/* 8. argument errors win over the flag: a NULL event is INVALID even when disabled */
TEST(null_event_invalid_even_when_disabled)
{
    T_STORE(s, 2);
    ryouiki_set_mouse_enabled(&s, 0);
    CHECK_INT(ryouiki_mouse_event(&s, NULL), RYOUIKI_ERR_INVALID);
}

/* 9. disabled: moves, releases and other buttons are also NOT_HANDLED (nothing special) */
TEST(disabled_other_events_not_handled)
{
    T_STORE(s, 4);
    RyouikiMouseEvent mv = mouse_ev(RYOUIKI_MOUSE_MOVE, RYOUIKI_BUTTON_NONE, 1, 0);
    RyouikiMouseEvent sec = mouse_ev(RYOUIKI_MOUSE_PRESS, RYOUIKI_BUTTON_SECONDARY, 1, 0);
    add_row(&s, 3);
    ryouiki_set_mouse_enabled(&s, 0);
    CHECK_INT(ryouiki_mouse_event(&s, &mv), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_mouse_event(&s, &sec), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

static const TCase cases[] = {
    T_CASE(enabled_by_default),
    T_CASE(zero_initialized_store_is_enabled),
    T_CASE(disabled_click_is_noop),
    T_CASE(toggle_back_on),
    T_CASE(null_arguments),
    T_CASE(keyboard_and_focus_at_unaffected),
    T_CASE(flag_survives_clear_and_reset_by_init),
    T_CASE(null_event_invalid_even_when_disabled),
    T_CASE(disabled_other_events_not_handled),
};
TEST_MAIN(cases)
