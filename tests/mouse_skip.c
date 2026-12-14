/* Feature: skipped regions (ryouiki_set_skip) and the fall-through policy of
   the pointer path (the keyboard side is tested in focus_skip.c). */
#include "mouse_util.h"

/* 1. a skipped topmost region is passed through: the region below gets focus */
TEST(skipped_top_falls_through)
{
    T_STORE(s, 4);
    add_overlap(&s);
    ryouiki_set_skip(&s, 2, 1);
    CHECK_INT(ryouiki_focus_at(&s, 5, 2), 1);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 2. every region under the point skipped: none found, focus unchanged */
TEST(all_skipped_keeps_focus)
{
    T_STORE(s, 4);
    Log log;
    add_overlap(&s);
    ryouiki_add(&s, 3, 20, 0, 2, 2);
    ryouiki_set_focus(&s, 3);
    ryouiki_set_skip(&s, 1, 1);
    ryouiki_set_skip(&s, 2, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_at(&s, 5, 2), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(log.n, 0);
}

/* 3. the click handler falls through too and reports HANDLED/NOT_HANDLED */
TEST(click_falls_through_skipped)
{
    T_STORE(s, 4);
    RyouikiMouseEvent inner = click_at(5, 2); /* inside both */
    RyouikiMouseEvent only_top = click_at(5, 2);
    add_overlap(&s);
    ryouiki_set_skip(&s, 2, 1);
    CHECK_INT(ryouiki_mouse_event(&s, &inner), RYOUIKI_MOUSE_HANDLED);
    CHECK_INT(ryouiki_focus(&s), 1);
    ryouiki_set_skip(&s, 1, 1);
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_mouse_event(&s, &only_top), RYOUIKI_MOUSE_NOT_HANDLED);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 4. a skipped region in the middle of three is bypassed in order */
TEST(middle_skipped_in_stack)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 0, 0, 10, 10);
    ryouiki_add(&s, 3, 0, 0, 10, 10);
    ryouiki_set_skip(&s, 3, 1);
    ryouiki_set_skip(&s, 2, 1);
    CHECK_INT(ryouiki_focus_at(&s, 4, 4), 1);
    ryouiki_set_skip(&s, 2, 0);
    CHECK_INT(ryouiki_focus_at(&s, 4, 4), 2);
    ryouiki_set_skip(&s, 3, 0);
    CHECK_INT(ryouiki_focus_at(&s, 4, 4), 3);
}

/* 5. set_skip error handling: NULL, id 0, unknown id; nothing changes */
TEST(set_skip_errors)
{
    T_STORE(s, 4);
    add_row(&s, 2);
    CHECK_INT(ryouiki_set_skip(NULL, 1, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_set_skip(&s, RYOUIKI_ID_NONE, 1), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_set_skip(&s, 55, 1), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_focus_at(&s, 0, 0), 1);
    CHECK_INT(ryouiki_focus_at(&s, 4, 0), 2);
}

/* 6. flag lifecycle: starts clear, any non-zero value is stored as 1, can be
      cleared, is reset by remove + re-add and visible through ryouiki_get */
TEST(flag_lifecycle)
{
    T_STORE(s, 4);
    RyouikiRegion r;
    add_row(&s, 2);
    CHECK_INT(ryouiki_get(&s, 1, &r), RYOUIKI_OK);
    CHECK_INT(r.skip, 0);
    CHECK_INT(ryouiki_set_skip(&s, 1, 7), RYOUIKI_OK);
    CHECK_INT(ryouiki_get(&s, 1, &r), RYOUIKI_OK);
    CHECK_INT(r.skip, 1);
    CHECK_INT(ryouiki_set_skip(&s, 1, 0), RYOUIKI_OK);
    CHECK_INT(ryouiki_get(&s, 1, &r), RYOUIKI_OK);
    CHECK_INT(r.skip, 0);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_remove(&s, 2);
    ryouiki_add(&s, 2, 4, 0, 3, 1);
    CHECK_INT(ryouiki_get(&s, 2, &r), RYOUIKI_OK);
    CHECK_INT(r.skip, 0);
}

/* 7. ryouiki_hit ignores the skip flag (hit stays purely geometric) */
TEST(hit_ignores_skip)
{
    T_STORE(s, 4);
    add_overlap(&s);
    ryouiki_set_skip(&s, 2, 1);
    ryouiki_set_skip(&s, 1, 1);
    CHECK_INT(ryouiki_hit(&s, 5, 2), 2);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
    CHECK_INT(ryouiki_hit(&s, 50, 50), RYOUIKI_ID_NONE);
}

/* 8. skipping the focused region: a click on it falls through, focus moves below */
TEST(click_on_skipped_focused_moves_focus_below)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(2), G(1) };
    add_overlap(&s);
    ryouiki_set_focus(&s, 2);
    ryouiki_set_skip(&s, 2, 1);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_at(&s, 5, 2), 1);
    CHECK(log_is(&log, 2, want));
}

static const TCase cases[] = {
    T_CASE(skipped_top_falls_through),
    T_CASE(all_skipped_keeps_focus),
    T_CASE(click_falls_through_skipped),
    T_CASE(middle_skipped_in_stack),
    T_CASE(set_skip_errors),
    T_CASE(flag_lifecycle),
    T_CASE(hit_ignores_skip),
    T_CASE(click_on_skipped_focused_moves_focus_below),
};
TEST_MAIN(cases)
