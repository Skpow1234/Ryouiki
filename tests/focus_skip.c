/* Feature: the skip flag on the keyboard path (next/prev skip skipped regions,
   set_focus refuses them, skipping the focused region does not blur it). */
#include "mouse_util.h"

/* 1. next passes over skipped regions */
TEST(next_skips_skipped)
{
    T_STORE(s, 6);
    add_row(&s, 5);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_skip(&s, 3, 1);
    CHECK_INT(ryouiki_focus_next(&s), 1);
    CHECK_INT(ryouiki_focus_next(&s), 4);
    CHECK_INT(ryouiki_focus_next(&s), 5);
}

/* 2. prev passes over skipped regions */
TEST(prev_skips_skipped)
{
    T_STORE(s, 6);
    add_row(&s, 5);
    ryouiki_set_skip(&s, 4, 1);
    ryouiki_set_skip(&s, 3, 1);
    CHECK_INT(ryouiki_focus_prev(&s), 5);
    CHECK_INT(ryouiki_focus_prev(&s), 2);
    CHECK_INT(ryouiki_focus_prev(&s), 1);
}

/* 3. wrap-around with skipped regions at both ends */
TEST(wrap_with_skipped_ends)
{
    T_STORE(s, 6);
    add_row(&s, 5);
    ryouiki_set_skip(&s, 1, 1);
    ryouiki_set_skip(&s, 5, 1);
    ryouiki_set_focus(&s, 4);
    CHECK_INT(ryouiki_focus_next(&s), 2); /* 5 and 1 skipped: wraps to 2 */
    CHECK_INT(ryouiki_focus_prev(&s), 4); /* 1 and 5 skipped: wraps back to 4 */
    CHECK_INT(ryouiki_focus_prev(&s), 3);
    CHECK_INT(ryouiki_focus_prev(&s), 2);
    CHECK_INT(ryouiki_focus_prev(&s), 4);
}

/* 4. with no focus, next/prev start at the first / last NON-skipped region */
TEST(no_focus_starts_at_first_or_last_unskipped)
{
    T_STORE(s, 4);
    RyouikiStore *p = &s;
    add_row(p, 4);
    ryouiki_set_skip(p, 1, 1);
    ryouiki_set_skip(p, 4, 1);
    CHECK_INT(ryouiki_focus_next(p), 2);
    ryouiki_set_focus(p, RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_prev(p), 3);
}

/* 5. every region skipped: next/prev report nothing (0) and change nothing */
TEST(all_skipped_reports_none)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 3);
    ryouiki_set_skip(&s, 1, 1);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_skip(&s, 3, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_next(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_prev(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(log.n, 0);
}

/* 6. every region skipped while one is focused: that focus is kept untouched */
TEST(all_skipped_keeps_existing_focus)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    ryouiki_set_skip(&s, 1, 1);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_skip(&s, 3, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_next(&s), RYOUIKI_ID_NONE); /* "nothing to focus" */
    CHECK_INT(ryouiki_focus_prev(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(log.n, 0);
}

/* 7. a lone non-skipped region keeps focus without events; if focus is on a
      skipped one it moves to the lone region */
TEST(single_unskipped_region)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(1), G(3) };
    add_row(&s, 3);
    ryouiki_set_skip(&s, 1, 1);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_focus(&s, 3);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_next(&s), 3);
    CHECK_INT(ryouiki_focus_prev(&s), 3);
    CHECK_INT(log.n, 0);
    ryouiki_set_skip(&s, 1, 0);
    ryouiki_set_focus(&s, 1);
    ryouiki_set_skip(&s, 1, 1); /* focused and skipped */
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_next(&s), 3);
    CHECK(log_is(&log, 2, want));
}

/* 8. set_focus on a skipped region is refused with RYOUIKI_ERR_SKIPPED, silently */
TEST(set_focus_on_skipped_refused)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    ryouiki_set_skip(&s, 2, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_set_focus(&s, 2), RYOUIKI_ERR_SKIPPED);
    CHECK_INT(ryouiki_focus(&s), 1);
    CHECK_INT(log.n, 0);
    ryouiki_set_skip(&s, 2, 0);
    CHECK_INT(ryouiki_set_focus(&s, 2), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 2);
}

/* 9. refusal also applies to the focused region once it was skipped; blur
      (id 0) always works */
TEST(set_focus_refused_for_focused_skipped_but_blur_works)
{
    T_STORE(s, 4);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    ryouiki_set_skip(&s, 2, 1);
    CHECK_INT(ryouiki_set_focus(&s, 2), RYOUIKI_ERR_SKIPPED);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(ryouiki_set_focus(&s, RYOUIKI_ID_NONE), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 10. error code value and check order: NULL, unknown id, then skipped */
TEST(skipped_error_code_and_order)
{
    T_STORE(s, 4);
    add_row(&s, 2);
    ryouiki_set_skip(&s, 1, 1);
    CHECK_INT(RYOUIKI_ERR_SKIPPED, -6);
    CHECK_INT(ryouiki_set_focus(NULL, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_set_focus(&s, 99), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_set_focus(&s, 1), RYOUIKI_ERR_SKIPPED);
}

/* 11. skipping the focused region does not blur it; next/prev then move on */
TEST(skip_on_focused_does_not_blur)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(2), G(3) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_set_skip(&s, 2, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(log.n, 0);
    CHECK_INT(ryouiki_focus_next(&s), 3);
    CHECK(log_is(&log, 2, want));
    ryouiki_set_focus(&s, 1);
    ryouiki_set_skip(&s, 1, 1);
    CHECK_INT(ryouiki_focus_prev(&s), 3); /* 1 skipped, 3 is the previous (wrap) */
}

/* 12. callback ordering is unchanged: BLUR(old) then GAIN(new), none for skipped ones */
TEST(callback_order_with_skipped)
{
    T_STORE(s, 5);
    Log log;
    LogEntry want[] = { G(1), B(1), G(3), B(3), G(1), B(1), G(3) };
    add_row(&s, 4);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_skip(&s, 4, 1);
    log_attach(&s, &log);
    ryouiki_focus_next(&s);
    ryouiki_focus_next(&s);
    ryouiki_focus_next(&s);
    ryouiki_focus_prev(&s);
    CHECK(log_is(&log, 7, want));
}

/* 13. interplay with the mouse: a click on a skipped region falls through, a
       click-focused region continues the Tab order, and set_skip is not gated by it */
TEST(mouse_and_keyboard_interplay)
{
    T_STORE(s, 4);
    RyouikiMouseEvent e = click_at(1, 1);
    RyouikiMouseEvent f = click_at(5, 2);
    add_overlap(&s); /* 1 below, 2 on top */
    ryouiki_add(&s, 3, 20, 0, 2, 2);
    ryouiki_set_skip(&s, 2, 1);
    CHECK_INT(ryouiki_mouse_event(&s, &f), RYOUIKI_MOUSE_HANDLED); /* falls to 1 */
    CHECK_INT(ryouiki_focus(&s), 1);
    CHECK_INT(ryouiki_focus_next(&s), 3); /* 2 is skipped for Tab too */
    CHECK_INT(ryouiki_mouse_event(&s, &e), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 1);
    CHECK_INT(ryouiki_focus_prev(&s), 3);
    ryouiki_set_mouse_enabled(&s, 0);
    CHECK_INT(ryouiki_focus_prev(&s), 1); /* keyboard unaffected by the mouse flag */
}

/* 14. removal keeps its semantics: the successor gets focus even if skipped */
TEST(removal_ignores_skip)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(1), G(2) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    ryouiki_set_skip(&s, 2, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK(log_is(&log, 2, want));
    CHECK_INT(ryouiki_focus_next(&s), 3); /* and Tab leaves the skipped region */
}

/* 15. a handler calling next/prev still gets the unchanged focus back */
typedef struct {
    RyouikiStore *s;
    RyouikiId next_rc;
    RyouikiId prev_rc;
    int set_rc;
} Walker;

static void walk(void *user, RyouikiFocusEvent event, RyouikiId id)
{
    Walker *w = (Walker *)user;
    (void)event;
    (void)id;
    w->next_rc = ryouiki_focus_next(w->s);
    w->prev_rc = ryouiki_focus_prev(w->s);
    w->set_rc = ryouiki_set_focus(w->s, 1);
}

TEST(handler_calls_unchanged_in_busy_state)
{
    T_STORE(s, 4);
    Walker w;
    memset(&w, 0, sizeof w);
    w.s = &s;
    add_row(&s, 3);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_focus_handler(&s, walk, &w);
    CHECK_INT(ryouiki_focus_next(&s), 1);
    CHECK_INT(w.next_rc, 1);
    CHECK_INT(w.prev_rc, 1);
    CHECK_INT(w.set_rc, RYOUIKI_ERR_BUSY);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 16. seeded randomized walk against a brute-force model with random skip flags */
TEST(property_next_prev_matches_model)
{
    enum { N = 7, ROUNDS = 300, STEPS = 30 };
    uint64_t rng = 0xD1B54A32D192ED03ULL;
    int round;

    for (round = 0; round < ROUNDS; round++) {
        T_STORE(s, N);
        int skip[N];
        int focus = -1; /* index, -1 = none */
        int i;
        int step;

        add_row(&s, N);
        for (i = 0; i < N; i++) {
            skip[i] = t_rng_range(&rng, 0, 2) == 0;
            ryouiki_set_skip(&s, (RyouikiId)(i + 1), skip[i]);
        }
        for (step = 0; step < STEPS; step++) {
            int forward = t_rng_range(&rng, 0, 1);
            int want = -1;
            int k;
            RyouikiId got;

            for (k = 0; k < N; k++) {
                int idx;
                if (focus < 0) {
                    idx = forward ? k : N - 1 - k;
                } else {
                    idx = forward ? (focus + 1 + k) % N : (focus + N - 1 - k) % N;
                }
                if (!skip[idx]) {
                    want = idx;
                    break;
                }
            }
            got = forward ? ryouiki_focus_next(&s) : ryouiki_focus_prev(&s);
            CHECK_INT(got, want < 0 ? RYOUIKI_ID_NONE : (RyouikiId)(want + 1));
            if (want >= 0) {
                focus = want;
            }
            CHECK_INT(ryouiki_focus(&s), focus < 0 ? RYOUIKI_ID_NONE : (RyouikiId)(focus + 1));
        }
    }
}

static const TCase cases[] = {
    T_CASE(next_skips_skipped),
    T_CASE(prev_skips_skipped),
    T_CASE(wrap_with_skipped_ends),
    T_CASE(no_focus_starts_at_first_or_last_unskipped),
    T_CASE(all_skipped_reports_none),
    T_CASE(all_skipped_keeps_existing_focus),
    T_CASE(single_unskipped_region),
    T_CASE(set_focus_on_skipped_refused),
    T_CASE(set_focus_refused_for_focused_skipped_but_blur_works),
    T_CASE(skipped_error_code_and_order),
    T_CASE(skip_on_focused_does_not_blur),
    T_CASE(callback_order_with_skipped),
    T_CASE(mouse_and_keyboard_interplay),
    T_CASE(removal_ignores_skip),
    T_CASE(handler_calls_unchanged_in_busy_state),
    T_CASE(property_next_prev_matches_model),
};
TEST_MAIN(cases)
