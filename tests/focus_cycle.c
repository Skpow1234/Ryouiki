/* Feature: ryouiki_focus_next / ryouiki_focus_prev (order, wrap-around,
   empty and single-region stores). */
#include "focus_log.h"

/* 1. next from no focus lands on the first region, prev on the last */
TEST(from_none_next_first_prev_last)
{
    T_STORE(a, 4);
    T_STORE(b, 4);
    add_row(&a, 4);
    add_row(&b, 4);
    CHECK_INT(ryouiki_focus_next(&a), 1);
    CHECK_INT(ryouiki_focus(&a), 1);
    CHECK_INT(ryouiki_focus_prev(&b), 4);
    CHECK_INT(ryouiki_focus(&b), 4);
}

/* 2. next walks the registration order and wraps from the last to the first */
TEST(next_walks_and_wraps)
{
    T_STORE(s, 3);
    static const RyouikiId want[] = { 1, 2, 3, 1, 2, 3, 1 };
    size_t i;
    add_row(&s, 3);
    for (i = 0; i < sizeof want / sizeof want[0]; i++) {
        CHECK_INT(ryouiki_focus_next(&s), want[i]);
        CHECK_INT(ryouiki_focus(&s), want[i]);
    }
}

/* 3. prev walks backwards and wraps from the first to the last */
TEST(prev_walks_and_wraps)
{
    T_STORE(s, 3);
    static const RyouikiId want[] = { 3, 2, 1, 3, 2, 1, 3 };
    size_t i;
    add_row(&s, 3);
    for (i = 0; i < sizeof want / sizeof want[0]; i++) {
        CHECK_INT(ryouiki_focus_prev(&s), want[i]);
    }
}

/* 4. next then prev returns to the same region (from every start) */
TEST(next_prev_are_inverse)
{
    T_STORE(s, 5);
    RyouikiId start;
    add_row(&s, 5);
    for (start = 1; start <= 5; start++) {
        ryouiki_set_focus(&s, start);
        ryouiki_focus_next(&s);
        CHECK_INT(ryouiki_focus_prev(&s), start);
        ryouiki_focus_prev(&s);
        CHECK_INT(ryouiki_focus_next(&s), start);
    }
}

/* 5. empty store: both return NONE and make no events */
TEST(empty_store)
{
    T_STORE(s, 3);
    Log log;
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_next(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_prev(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(log.n, 0);
}

/* 6. NULL store returns NONE */
TEST(null_store)
{
    CHECK_INT(ryouiki_focus_next(NULL), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_prev(NULL), RYOUIKI_ID_NONE);
}

/* 7. a single region: next/prev keep returning it, no events after the first */
TEST(single_region)
{
    T_STORE(s, 2);
    Log log;
    LogEntry want[] = { G(7) };
    ryouiki_add(&s, 7, 0, 0, 4, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_next(&s), 7);
    CHECK_INT(ryouiki_focus_next(&s), 7);
    CHECK_INT(ryouiki_focus_prev(&s), 7);
    CHECK_INT(ryouiki_focus_prev(&s), 7);
    CHECK(log_is(&log, 1, want));
}

/* 8. focus order is registration order, not id order or geometry */
TEST(order_is_registration_order)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 30, 50, 9, 2, 1);
    ryouiki_add(&s, 10, 0, 0, 2, 1);
    ryouiki_add(&s, 20, 20, 5, 2, 1);
    CHECK_INT(ryouiki_focus_next(&s), 30);
    CHECK_INT(ryouiki_focus_next(&s), 10);
    CHECK_INT(ryouiki_focus_next(&s), 20);
    CHECK_INT(ryouiki_focus_next(&s), 30);
    CHECK_INT(ryouiki_focus_prev(&s), 20);
}

/* 9. adding a region never moves focus; the new region is last in the cycle */
TEST(add_appends_to_cycle)
{
    T_STORE(s, 4);
    add_row(&s, 2);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(ryouiki_add(&s, 3, 20, 0, 3, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(ryouiki_focus_next(&s), 3);
    CHECK_INT(ryouiki_focus_next(&s), 1);
}

/* 10. next/prev continue from an explicit set_focus */
TEST(cycle_continues_from_set_focus)
{
    T_STORE(s, 5);
    add_row(&s, 5);
    ryouiki_set_focus(&s, 4);
    CHECK_INT(ryouiki_focus_next(&s), 5);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(ryouiki_focus_prev(&s), 1);
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_next(&s), 1);
}

/* 11. a removed-and-re-added id moves to the end of the cycle */
TEST(readded_id_is_last)
{
    T_STORE(s, 3);
    add_row(&s, 3);
    ryouiki_remove(&s, 1);
    ryouiki_add(&s, 1, 0, 0, 3, 1);
    CHECK_INT(ryouiki_focus_next(&s), 2);
    CHECK_INT(ryouiki_focus_next(&s), 3);
    CHECK_INT(ryouiki_focus_next(&s), 1);
    CHECK_INT(ryouiki_focus_next(&s), 2);
}

/* 12. clear then rebuild: focus order restarts with the new registrations */
TEST(rebuild_restarts_order)
{
    T_STORE(s, 4);
    add_row(&s, 4);
    ryouiki_focus_next(&s);
    ryouiki_clear(&s);
    ryouiki_add(&s, 9, 0, 0, 1, 1);
    ryouiki_add(&s, 8, 5, 0, 1, 1);
    CHECK_INT(ryouiki_focus_next(&s), 9);
    CHECK_INT(ryouiki_focus_next(&s), 8);
    CHECK_INT(ryouiki_focus_next(&s), 9);
}

static const TCase cases[] = {
    T_CASE(from_none_next_first_prev_last),
    T_CASE(next_walks_and_wraps),
    T_CASE(prev_walks_and_wraps),
    T_CASE(next_prev_are_inverse),
    T_CASE(empty_store),
    T_CASE(null_store),
    T_CASE(single_region),
    T_CASE(order_is_registration_order),
    T_CASE(add_appends_to_cycle),
    T_CASE(cycle_continues_from_set_focus),
    T_CASE(readded_id_is_last),
    T_CASE(rebuild_restarts_order),
};
TEST_MAIN(cases)
