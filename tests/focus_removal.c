/* Feature: focus interplay with ryouiki_remove and ryouiki_clear. */
#include "focus_log.h"

/* 1. removing the focused region in the middle moves focus to the one after it */
TEST(remove_focused_middle_goes_to_next)
{
    T_STORE(s, 5);
    add_row(&s, 4);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(ryouiki_remove(&s, 2), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(ryouiki_focus_next(&s), 4);
    CHECK_INT(ryouiki_focus_next(&s), 1);
}

/* 2. removing the focused last region wraps focus to the first */
TEST(remove_focused_last_wraps_to_first)
{
    T_STORE(s, 5);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 3);
    CHECK_INT(ryouiki_remove(&s, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 3. removing the focused first region focuses the new first */
TEST(remove_focused_first)
{
    T_STORE(s, 5);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 1);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 2);
}

/* 4. removing the only (focused) region leaves focus none */
TEST(remove_only_focused_region)
{
    T_STORE(s, 2);
    Log log;
    LogEntry want[] = { B(5) };
    ryouiki_add(&s, 5, 0, 0, 2, 1);
    ryouiki_set_focus(&s, 5);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_remove(&s, 5), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK(log_is(&log, 1, want));
}

/* 5. removing a non-focused region keeps focus and makes no events */
TEST(remove_other_keeps_focus)
{
    T_STORE(s, 5);
    Log log;
    add_row(&s, 4);
    ryouiki_set_focus(&s, 3);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(ryouiki_remove(&s, 4), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(log.n, 0);
}

/* 6. removing the focused region signals BLUR(removed) then GAIN(successor);
      the handler already sees the new state */
TEST(remove_focused_signals_blur_then_gain)
{
    T_STORE(s, 5);
    Log log;
    LogEntry want[] = { B(2), G(3) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    log.probe = &s;
    ryouiki_remove(&s, 2);
    CHECK(log_is(&log, 2, want));
    CHECK_INT(log.focus_seen_in_handler, 3);
    CHECK_INT(ryouiki_get(&s, 2, &(RyouikiRegion){ 0 }), RYOUIKI_ERR_NOT_FOUND);
}

/* 7. failed remove (unknown id) does not disturb focus */
TEST(failed_remove_keeps_focus)
{
    T_STORE(s, 3);
    Log log;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_remove(&s, 77), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_remove(&s, RYOUIKI_ID_NONE), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(log.n, 0);
}

/* 8. clear resets focus to none and signals BLUR for the old one */
TEST(clear_resets_focus)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(2) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK(log_is(&log, 1, want));
}

/* 9. clear without focus makes no events; clear is idempotent */
TEST(clear_without_focus_is_silent)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 3);
    log_attach(&s, &log);
    ryouiki_clear(&s);
    ryouiki_clear(&s);
    CHECK_INT(log.n, 0);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    ryouiki_clear(NULL);
}

/* 10. the old focus id is not valid after clear; the same id can be refocused */
TEST(focus_after_clear_and_readd)
{
    T_STORE(s, 4);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_set_focus(&s, 2), RYOUIKI_ERR_NOT_FOUND);
    add_row(&s, 3);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_set_focus(&s, 2), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 2);
}

/* 11. a re-added id is not focused automatically, and removing then re-adding the
       focused id ends with focus on the successor, not on the new registration */
TEST(readd_after_removing_focused)
{
    T_STORE(s, 4);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    ryouiki_remove(&s, 2);
    ryouiki_add(&s, 2, 4, 0, 3, 1);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(ryouiki_focus_next(&s), 2); /* re-added id is last in the cycle */
}

/* 12. removing every region one by one ends with no focus */
TEST(remove_all_ends_with_no_focus)
{
    T_STORE(s, 4);
    RyouikiId id;
    add_row(&s, 4);
    ryouiki_set_focus(&s, 2);
    for (id = 1; id <= 4; id++) {
        CHECK_INT(ryouiki_remove(&s, id), RYOUIKI_OK);
    }
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_next(&s), RYOUIKI_ID_NONE);
}

static const TCase cases[] = {
    T_CASE(remove_focused_middle_goes_to_next),
    T_CASE(remove_focused_last_wraps_to_first),
    T_CASE(remove_focused_first),
    T_CASE(remove_only_focused_region),
    T_CASE(remove_other_keeps_focus),
    T_CASE(remove_focused_signals_blur_then_gain),
    T_CASE(failed_remove_keeps_focus),
    T_CASE(clear_resets_focus),
    T_CASE(clear_without_focus_is_silent),
    T_CASE(focus_after_clear_and_readd),
    T_CASE(readd_after_removing_focused),
    T_CASE(remove_all_ends_with_no_focus),
};
TEST_MAIN(cases)
