/* Feature: ryouiki_focus_at (focus the region under a point). */
#include "mouse_util.h"

/* 1. a point inside a region focuses it and returns its id */
TEST(inside_focuses_region)
{
    T_STORE(s, 4);
    add_row(&s, 3);
    CHECK_INT(ryouiki_focus_at(&s, 5, 0), 2);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(ryouiki_focus_at(&s, 0, 0), 1);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 2. a miss returns none and keeps the current focus (and makes no events) */
TEST(miss_keeps_focus)
{
    T_STORE(s, 4);
    Log log;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 2);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_at(&s, 3, 0), RYOUIKI_ID_NONE); /* gap between 1 and 2 */
    CHECK_INT(ryouiki_focus_at(&s, 5, 7), RYOUIKI_ID_NONE); /* below the row */
    CHECK_INT(ryouiki_focus_at(&s, -1, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&s), 2);
    CHECK_INT(log.n, 0);
}

/* 3. boundaries: left/top edge inside, right/bottom edge outside (half-open) */
TEST(half_open_boundaries)
{
    T_STORE(s, 2);
    ryouiki_add(&s, 7, 2, 3, 4, 2); /* cols 2..5, rows 3..4 */
    CHECK_INT(ryouiki_focus_at(&s, 2, 3), 7);                  /* top-left */
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&s, 5, 4), 7);                  /* last cell */
    ryouiki_set_focus(&s, RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&s, 6, 3), RYOUIKI_ID_NONE);    /* x + w */
    CHECK_INT(ryouiki_focus_at(&s, 2, 5), RYOUIKI_ID_NONE);    /* y + h */
    CHECK_INT(ryouiki_focus_at(&s, 1, 3), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&s, 2, 2), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&s), RYOUIKI_ID_NONE);
}

/* 4. overlap / z-order: the later registration is on top and gets the focus */
TEST(overlap_topmost_wins)
{
    T_STORE(s, 4);
    add_overlap(&s);
    CHECK_INT(ryouiki_focus_at(&s, 5, 2), 2);  /* inside both */
    CHECK_INT(ryouiki_focus_at(&s, 1, 1), 1);  /* only the lower one */
    CHECK_INT(ryouiki_focus_at(&s, 8, 2), 1);  /* just right of the top one */
    CHECK_INT(ryouiki_focus_at(&s, 4, 1), 2);  /* top one's corner */
}

/* 5. NULL, empty and zero-capacity stores */
TEST(null_and_empty_store)
{
    T_STORE(s, 2);
    RyouikiStore zero;
    memset(&zero, 0, sizeof zero);
    CHECK_INT(ryouiki_focus_at(NULL, 0, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&s, 0, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&zero, 0, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus(&zero), RYOUIKI_ID_NONE);
}

/* 6. extreme points never overflow or crash; the largest hittable cell works */
TEST(extreme_coordinates)
{
    T_STORE(s, 2);
    ryouiki_add(&s, 1, INT_MAX - 2, INT_MIN, 2, 3); /* cols MAX-2..MAX-1, rows MIN..MIN+2 */
    CHECK_INT(ryouiki_focus_at(&s, INT_MAX, INT_MIN), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&s, INT_MIN, INT_MAX), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_focus_at(&s, INT_MAX - 1, INT_MIN + 2), 1);
    CHECK_INT(ryouiki_focus(&s), 1);
}

/* 7. hit testing stays independent of focus: focus_at does not alter ryouiki_hit */
TEST(hit_is_independent_of_focus)
{
    T_STORE(s, 4);
    add_overlap(&s);
    CHECK_INT(ryouiki_hit(&s, 5, 2), 2);
    ryouiki_focus_at(&s, 1, 1); /* focus the lower region */
    CHECK_INT(ryouiki_hit(&s, 5, 2), 2); /* still the topmost, focus does not matter */
    ryouiki_set_skip(&s, 2, 1);
    CHECK_INT(ryouiki_hit(&s, 5, 2), 2); /* skip does not change hit either */
    CHECK_INT(ryouiki_focus_at(&s, 5, 2), 1); /* but focus_at falls through */
}

/* 8. focusing the already-focused region returns its id without events */
TEST(already_focused_no_events)
{
    T_STORE(s, 3);
    Log log;
    add_row(&s, 3);
    ryouiki_set_focus(&s, 3);
    log_attach(&s, &log);
    CHECK_INT(ryouiki_focus_at(&s, 9, 0), 3);
    CHECK_INT(ryouiki_focus_at(&s, 8, 0), 3);
    CHECK_INT(log.n, 0);
    CHECK_INT(ryouiki_focus(&s), 3);
}

/* 9. cleared / removed regions are no longer targets */
TEST(removed_region_not_a_target)
{
    T_STORE(s, 3);
    add_row(&s, 3);
    ryouiki_remove(&s, 2);
    CHECK_INT(ryouiki_focus_at(&s, 5, 0), RYOUIKI_ID_NONE);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_focus_at(&s, 0, 0), RYOUIKI_ID_NONE);
}

/* 10. seeded randomized comparison with a brute-force model (skip flags included) */
TEST(property_matches_model)
{
    enum { N = 6, ROUNDS = 400 };
    uint64_t rng = 0x9E3779B97F4A7C15ULL;
    int round;

    for (round = 0; round < ROUNDS; round++) {
        T_STORE(s, N);
        RyouikiRegion model[N];
        int i, p;

        for (i = 0; i < N; i++) {
            int x = t_rng_range(&rng, -4, 12);
            int y = t_rng_range(&rng, -4, 12);
            int w = t_rng_range(&rng, 1, 8);
            int h = t_rng_range(&rng, 1, 8);
            int skip = t_rng_range(&rng, 0, 2) == 0;
            CHECK_INT(ryouiki_add(&s, (RyouikiId)(i + 1), x, y, w, h), RYOUIKI_OK);
            CHECK_INT(ryouiki_set_skip(&s, (RyouikiId)(i + 1), skip), RYOUIKI_OK);
            model[i].id = (RyouikiId)(i + 1);
            model[i].x = x;
            model[i].y = y;
            model[i].w = w;
            model[i].h = h;
            model[i].skip = skip;
        }
        for (p = 0; p < 20; p++) {
            int col = t_rng_range(&rng, -6, 20);
            int row = t_rng_range(&rng, -6, 20);
            RyouikiId want = RYOUIKI_ID_NONE;
            RyouikiId before = ryouiki_focus(&s);
            for (i = N - 1; i >= 0; i--) {
                const RyouikiRegion *r = &model[i];
                if (!r->skip && col >= r->x && col < r->x + r->w && row >= r->y &&
                    row < r->y + r->h) {
                    want = r->id;
                    break;
                }
            }
            CHECK_INT(ryouiki_focus_at(&s, col, row), want);
            CHECK_INT(ryouiki_focus(&s), want != RYOUIKI_ID_NONE ? want : before);
        }
    }
}

static const TCase cases[] = {
    T_CASE(inside_focuses_region),
    T_CASE(miss_keeps_focus),
    T_CASE(half_open_boundaries),
    T_CASE(overlap_topmost_wins),
    T_CASE(null_and_empty_store),
    T_CASE(extreme_coordinates),
    T_CASE(hit_is_independent_of_focus),
    T_CASE(already_focused_no_events),
    T_CASE(removed_region_not_a_target),
    T_CASE(property_matches_model),
};
TEST_MAIN(cases)
