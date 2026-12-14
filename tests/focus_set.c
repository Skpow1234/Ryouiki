/* Feature: ryouiki_focus / ryouiki_set_focus (initial state, set, blur, errors)
   and ryouiki_set_focus_handler. */
#include "focus_log.h"

/* 1. initial focus is none, for init'ed and for zero-initialized stores */
TEST(initial_focus_is_none)
{
    T_STORE(s, 3);
    RyouikiStore zero;
    memset(&zero, 0, sizeof zero);
    add_row(&s, 3);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&zero), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_set_focus(&zero, 1), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_focus_next(&zero), RYOUIKI_ID_NONE);
}

/* 2. set_focus focuses a registered region and ryouiki_focus reports it */
TEST(set_focus_basic)
{
    T_STORE(s, 4);
    add_row(&s, 4);
    CHECK_INT(ryouiki_set_focus(&s, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(ryouiki_set_focus(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 1);
    CHECK_INT(ryouiki_set_focus(&s, 4), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), 4);
}

/* 3. focusing an unknown id is NOT_FOUND and changes nothing (no events) */
TEST(set_focus_unknown_id)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 2);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_set_focus(&s, 99), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(log.n, 0);
}

/* 4. id 0 blurs: focus becomes none, and blurring again is a no-op */
TEST(set_focus_none_blurs)
{
    T_STORE(s, 4);
    Log log;
    LogEntry want[] = { B(2) };
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_set_focus(&s, RYOUIKI_ID_NONE), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK(log_is(&log, 1, want));
    CHECK_INT(ryouiki_set_focus(&s, RYOUIKI_ID_NONE), RYOUIKI_OK);
    CHECK_INT(log.n, 1);
}

/* 5. NULL store: set_focus is INVALID, focus is none, handler install INVALID */
TEST(null_store)
{
    CHECK_INT(ryouiki_set_focus(NULL, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_set_focus(NULL, RYOUIKI_ID_NONE), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_focus(NULL), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_set_focus_handler(NULL, log_handler, NULL), RYOUIKI_ERR_INVALID);
}

/* 6. empty store: only id 0 is accepted */
TEST(set_focus_on_empty_store)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_set_focus(&s, 1), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_set_focus(&s, RYOUIKI_ID_NONE), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 7. set_focus works without a handler, and a handler can be removed again */
TEST(handler_optional_and_removable)
{
    T_STORE(s, 3);
    Log log;
    add_row(&s, 3);
    CHECK_INT(ryouiki_set_focus(&s, 1), RYOUIKI_OK);
    log_attach(&s, &log);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(log.n, 2);
    CHECK_INT(ryouiki_set_focus_handler(&s, NULL, NULL), RYOUIKI_OK);
    ryouiki_set_focus(&s, 3);
    CHECK_INT(log.n, 2);
    CHECK_INT(ryouiki_focus(&s), 3);
}

/* 8. installing a handler never calls it; the user pointer is passed back */
TEST(handler_install_is_silent_and_gets_user)
{
    T_STORE(s, 2);
    Log first;
    Log second;
    add_row(&s, 2);
    ryouiki_set_focus(&s, 1);
    memset(&first, 0, sizeof first);
    memset(&second, 0, sizeof second);
    CHECK_INT(ryouiki_set_focus_handler(&s, log_handler, &first), RYOUIKI_OK);
    CHECK_INT(first.n, 0);
    ryouiki_set_focus(&s, 2);
    CHECK_INT(first.n, 2);
    ryouiki_set_focus_handler(&s, log_handler, &second);
    ryouiki_set_focus(&s, 1);
    CHECK_INT(first.n, 2);
    CHECK_INT(second.n, 2);
}

/* 9. ryouiki_init resets focus and handler of a reused store */
TEST(init_resets_focus_and_handler)
{
    T_STORE(s, 3);
    Log log;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_init(&s, s_mem, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_count(&s), 0);
    add_row(&s, 2);
    ryouiki_set_focus(&s, 1);
    CHECK_INT(log.n, 0);
}

/* 10. a failed init leaves an existing store (and its focus) untouched */
TEST(failed_init_keeps_focus)
{
    T_STORE(s, 3);
    add_row(&s, 3);
    ryouiki_set_focus(&s, 3);
    CHECK_INT(ryouiki_init(&s, NULL, 5), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_focus(&s), 3);
    CHECK_INT(ryouiki_count(&s), 3);
}

/* 11. focus is independent of z-order and of geometry (overlap does not matter) */
TEST(focus_independent_of_geometry)
{
    T_STORE(s, 3);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 0, 0, 10, 10); /* on top of 1 */
    CHECK_INT(ryouiki_set_focus(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 2);
    CHECK_INT(ryouiki_focus(&s), 1);
}

static const TCase cases[] = {
    T_CASE(initial_focus_is_none),
    T_CASE(set_focus_basic),
    T_CASE(set_focus_unknown_id),
    T_CASE(set_focus_none_blurs),
    T_CASE(null_store),
    T_CASE(set_focus_on_empty_store),
    T_CASE(handler_optional_and_removable),
    T_CASE(handler_install_is_silent_and_gets_user),
    T_CASE(init_resets_focus_and_handler),
    T_CASE(failed_init_keeps_focus),
    T_CASE(focus_independent_of_geometry),
};
TEST_MAIN(cases)
