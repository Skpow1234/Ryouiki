/* Feature: blur/focus signaling (handler calls, order, no-op transitions,
   re-entrancy guard). */
#include "focus_log.h"

/* 1. a change signals BLUR(old) first, then GAIN(new) */
TEST(blur_then_gain_order)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(1), G(3) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    log_attach(&s, &log);
    ryouiki_set_focus(&s, 3);
    CHECK(log_is(&log, 2, want));
}

/* 2. the first focus (from none) is only a GAIN; blur to none is only a BLUR */
TEST(none_transitions_are_single_events)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { G(2), B(2) };
    add_row(&s, 3);
    log_attach(&s, &log);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(log.n, 1);
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK(log_is(&log, 2, want));
}

/* 3. no events when focus does not change: same id, blur when blurred, unknown id */
TEST(no_events_without_change)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 3);
    log_attach(&s, &log);
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK_INT(log.n, 0);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(log.n, 1);
    ryouiki_set_focus(&s, 2);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(log.n, 1);
    ryouiki_set_focus(&s, 55);
    CHECK_INT(log.n, 1);
}

/* 4. next/prev signal like set_focus: BLUR(old) then GAIN(new), including wrap */
TEST(next_prev_signal_pairs)
{
    T_STORE(s, 3);
    Log log;
    LogEntry want_wrap[] = { B(3), G(1) };
    LogEntry want_back[] = { B(1), G(3) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 3);
    log_attach(&s, &log);
    ryouiki_focus_next(&s);
    CHECK(log_is(&log, 2, want_wrap));
    log_attach(&s, &log);
    ryouiki_focus_prev(&s);
    CHECK(log_is(&log, 2, want_back));
}

/* 5. a Tab walk produces exactly one BLUR/GAIN pair per step after the first */
TEST(tab_walk_event_sequence)
{
    T_STORE(s, 3);
    Log log;
    LogEntry want[] = { G(1), B(1), G(2), B(2), G(3), B(3), G(1) };
    int i;
    add_row(&s, 3);
    log_attach(&s, &log);
    for (i = 0; i < 4; i++) {
        ryouiki_focus_next(&s);
    }
    CHECK(log_is(&log, 7, want));
}

/* 6. the handler sees the already-updated store */
TEST(handler_sees_new_state)
{
    T_STORE(s, 3);
    Log log;
    add_row(&s, 3);
    log_attach(&s, &log);
    log.probe = &s;
    ryouiki_set_focus(&s, 2);
    CHECK_INT(log.focus_seen_in_handler, 2);
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK_INT(log.focus_seen_in_handler, RYOUIKI_ID_NONE);
}

/* ---- re-entrancy: a handler that tries to mutate the store ------------- */

typedef struct {
    RyouikiStore *s;
    int add_rc;
    int remove_rc;
    int set_rc;
    int handler_rc;
    RyouikiId next_rc;
    RyouikiId prev_rc;
    size_t count_after_clear;
    int calls;
} Meddler;

static void meddle(void *user, RyouikiFocusEvent event, RyouikiId id)
{
    Meddler *m = (Meddler *)user;
    (void)event;
    (void)id;
    m->calls++;
    m->add_rc = ryouiki_add(m->s, 99, 0, 0, 1, 1);
    m->remove_rc = ryouiki_remove(m->s, 1);
    m->set_rc = ryouiki_set_focus(m->s, 3);
    m->handler_rc = ryouiki_set_focus_handler(m->s, NULL, NULL);
    m->next_rc = ryouiki_focus_next(m->s);
    m->prev_rc = ryouiki_focus_prev(m->s);
    ryouiki_clear(m->s);
    m->count_after_clear = ryouiki_count(m->s);
}

/* 7. mutating calls from inside the handler are rejected with BUSY and do nothing */
TEST(reentrant_calls_are_busy)
{
    T_STORE(s, 4);
    Meddler m;
    memset(&m, 0, sizeof m);
    m.s = &s;
    add_row(&s, 3);
    ryouiki_set_focus_handler(&s, meddle, &m);
    CHECK_INT(ryouiki_set_focus(&s, 2), RYOUIKI_OK);
    CHECK_INT(m.calls, 1);
    CHECK_INT(m.add_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(m.remove_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(m.set_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(m.handler_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(m.next_rc, 2);
    CHECK_INT(m.prev_rc, 2);
    CHECK_INT(m.count_after_clear, 3);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(ryouiki_count(&s), 3);
}

/* 8. after the handler returns the store is usable again (busy flag cleared) */
TEST(busy_flag_cleared_after_handler)
{
    T_STORE(s, 4);
    Meddler m;
    memset(&m, 0, sizeof m);
    m.s = &s;
    add_row(&s, 3);
    ryouiki_set_focus_handler(&s, meddle, &m);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(ryouiki_set_focus_handler(&s, NULL, NULL), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 4, 12, 0, 3, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_set_focus(&s, 3), RYOUIKI_OK);
}

/* 9. a remove that moves focus calls the handler with the store consistent and
      the same busy protection (the removal itself completed) */
TEST(remove_signal_runs_after_removal)
{
    T_STORE(s, 4);
    Meddler m;
    memset(&m, 0, sizeof m);
    m.s = &s;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    ryouiki_set_focus_handler(&s, meddle, &m);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(m.calls, 2); /* BLUR(1) and GAIN(2) */
    CHECK_INT(ryouiki_count(&s), 2);
    CHECK_INT(ryouiki_focus(&s), 2);
}

/* 10. no handler means no calls and no problems for any transition */
TEST(no_handler_is_fine)
{
    T_STORE(s, 3);
    add_row(&s, 3);
    CHECK_INT(ryouiki_focus_next(&s), 1);
    CHECK_INT(ryouiki_set_focus(&s, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_remove(&s, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 1);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 11. the event enum values are stable and distinct */
TEST(event_values)
{
    CHECK_INT(RYOUIKI_FOCUS_BLUR, 0);
    CHECK_INT(RYOUIKI_FOCUS_GAIN, 1);
    CHECK_INT(RYOUIKI_ERR_BUSY, -5);
}

static const TCase cases[] = {
    T_CASE(blur_then_gain_order),
    T_CASE(none_transitions_are_single_events),
    T_CASE(no_events_without_change),
    T_CASE(next_prev_signal_pairs),
    T_CASE(tab_walk_event_sequence),
    T_CASE(handler_sees_new_state),
    T_CASE(reentrant_calls_are_busy),
    T_CASE(busy_flag_cleared_after_handler),
    T_CASE(remove_signal_runs_after_removal),
    T_CASE(no_handler_is_fine),
    T_CASE(event_values),
};
TEST_MAIN(cases)
