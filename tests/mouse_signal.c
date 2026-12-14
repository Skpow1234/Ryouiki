/* Feature: click-to-focus signals blur/focus exactly like keyboard focus. */
#include "mouse_util.h"

/* 1. a click that changes focus makes BLUR(old) then GAIN(new) */
TEST(click_signals_blur_then_gain)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(1), G(3) };
    RyouikiMouseEvent e = click_at(9, 0);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK(log_is(&log, 2, want));
}

/* 2. the first click (from no focus) is a single GAIN */
TEST(first_click_is_single_gain)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { G(2) };
    RyouikiMouseEvent e = click_at(5, 0);
    add_row(&s, 3);
    log_attach(&s, &log);
    ryouiki_mouse_event(&s, &e);
    CHECK(log_is(&log, 1, want));
}

/* 3. same sequence as keyboard: a click walk equals the matching set_focus walk */
TEST(click_walk_matches_set_focus_walk)
{
    T_STORE(a, 4);
    T_STORE(b, 4);
    Log la;
    Log lb;
    static const int cols[] = { 0, 9, 4, 4, 0, 8 }; /* regions 1,3,2,2,1,3 */
    static const RyouikiId ids[] = { 1, 3, 2, 2, 1, 3 };
    size_t i;
    add_row(&a, 3);
    add_row(&b, 3);
    log_attach(&a, &la);
    log_attach(&b, &lb);
    for (i = 0; i < sizeof cols / sizeof cols[0]; i++) {
        RyouikiMouseEvent e = click_at(cols[i], 0);
        ryouiki_mouse_event(&a, &e);
        ryouiki_set_focus(&b, ids[i]);
        CHECK_INT(ryouiki_focus(&a), ryouiki_focus(&b));
    }
    CHECK_INT(la.n, lb.n);
    CHECK(la.n > 0 && la.n <= LOG_MAX);
    for (i = 0; i < (size_t)la.n && i < (size_t)lb.n; i++) {
        CHECK_INT(la.e[i].event, lb.e[i].event);
        CHECK_INT(la.e[i].id, lb.e[i].id);
    }
}

/* 4. misses, moves and failed requests make no handler calls at all */
TEST(non_events_make_no_calls)
{
    T_STORE(s, 4);
    Log log;
    RyouikiMouseEvent miss = click_at(3, 0);
    RyouikiMouseEvent move = mouse_ev(RYOUIKI_MOUSE_MOVE, RYOUIKI_BUTTON_NONE, 5, 0);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    ryouiki_mouse_event(&s, &miss);
    ryouiki_mouse_event(&s, &move);
    ryouiki_mouse_event(&s, NULL);
    ryouiki_focus_at(&s, 3, 0);
    CHECK_INT(log.n, 0);
}

/* 5. the handler sees the already-updated store (focus is the clicked region) */
TEST(handler_sees_new_focus)
{
    T_STORE(s, 4);
    Log log;
    RyouikiMouseEvent e = click_at(9, 0);
    add_row(&s, 3);
    log_attach(&s, &log);
    log.probe = &s;
    ryouiki_mouse_event(&s, &e);
    CHECK_INT(log.focus_seen_in_handler, 3);
}

/* 6. keyboard continues from the clicked region */
TEST(keyboard_continues_from_click)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(5, 0);
    add_row(&s, 3);
    ryouiki_mouse_event(&s, &e);
    CHECK_INT(ryouiki_focus_next(&s), 3);
    CHECK_INT(ryouiki_focus_next(&s), 1);
    ryouiki_mouse_event(&s, &e);
    CHECK_INT(ryouiki_focus_prev(&s), 1);
}

/* ---- re-entrancy: a handler that feeds the pointer path ----------------- */

typedef struct {
    RyouikiStore *s;
    RyouikiId focus_at_rc;
    int event_rc;
    int skip_rc;
    int enable_rc;
    int calls;
} Pointer;

static void poke(void *user, RyouikiFocusEvent event, RyouikiId id)
{
    Pointer *p = (Pointer *)user;
    RyouikiMouseEvent e = click_at(0, 0);
    (void)event;
    (void)id;
    p->calls++;
    p->focus_at_rc = ryouiki_focus_at(p->s, 0, 0);
    p->event_rc = ryouiki_mouse_event(p->s, &e);
    p->skip_rc = ryouiki_set_skip(p->s, 1, 1);
    p->enable_rc = ryouiki_set_mouse_enabled(p->s, 0);
}

/* 7. from inside a focus handler the pointer path is rejected and changes nothing */
TEST(pointer_calls_in_handler_are_busy)
{
    T_STORE(s, 4);
    Pointer p;
    RyouikiMouseEvent e = click_at(9, 0);
    RyouikiRegion r;
    memset(&p, 0, sizeof p);
    p.s = &s;
    add_row(&s, 3);
    ryouiki_set_focus_handler(&s, poke, &p);
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(p.calls, 1); /* GAIN(3) only; focus_at inside did nothing */
    CHECK_INT(p.focus_at_rc, RYOUIKI_ID_NONE);
    CHECK_INT(p.event_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(p.skip_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(p.enable_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(ryouiki_mouse_enabled(&s), 1);
    CHECK_INT(ryouiki_get(&s, 1, &r), RYOUIKI_OK);
    CHECK_INT(r.skip, 0);
}

/* 8. the busy flag is cleared afterwards: the pointer path works again */
TEST(pointer_path_usable_after_handler)
{
    T_STORE(s, 4);
    Pointer p;
    RyouikiMouseEvent e = click_at(9, 0);
    RyouikiMouseEvent f = click_at(0, 0);
    memset(&p, 0, sizeof p);
    p.s = &s;
    add_row(&s, 3);
    ryouiki_set_focus_handler(&s, poke, &p);
    ryouiki_mouse_event(&s, &e);
    CHECK_INT(ryouiki_set_skip(&s, 2, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_set_mouse_enabled(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_mouse_event(&s, &f), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 1);
}

static const TCase cases[] = {
    T_CASE(click_signals_blur_then_gain),
    T_CASE(first_click_is_single_gain),
    T_CASE(click_walk_matches_set_focus_walk),
    T_CASE(non_events_make_no_calls),
    T_CASE(handler_sees_new_focus),
    T_CASE(keyboard_continues_from_click),
    T_CASE(pointer_calls_in_handler_are_busy),
    T_CASE(pointer_path_usable_after_handler),
};
TEST_MAIN(cases)
