/* Feature: ryouiki_hit on a single region and on disjoint regions
   (half-open edges: [x, x+w) x [y, y+h)). */
#include "test_util.h"

/* 1. points inside hit; the id is returned */
TEST(inside_hits)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 9, 10, 5, 20, 8);
    CHECK_INT(ryouiki_hit(&s, 10, 5), 9);
    CHECK_INT(ryouiki_hit(&s, 15, 8), 9);
    CHECK_INT(ryouiki_hit(&s, 29, 12), 9);
}

/* 2. points outside miss (0) on every side */
TEST(outside_misses)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 9, 10, 5, 20, 8);
    CHECK_INT(ryouiki_hit(&s, 9, 8), RYOUIKI_ID_NONE);  /* left */
    CHECK_INT(ryouiki_hit(&s, 30, 8), RYOUIKI_ID_NONE); /* right */
    CHECK_INT(ryouiki_hit(&s, 15, 4), RYOUIKI_ID_NONE); /* above */
    CHECK_INT(ryouiki_hit(&s, 15, 13), RYOUIKI_ID_NONE); /* below */
    CHECK_INT(ryouiki_hit(&s, 0, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 100, 100), RYOUIKI_ID_NONE);
}

/* 3. the left/top edges are inside, the right/bottom edges are outside */
TEST(half_open_edges)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 2, 3, 4, 5); /* cols 2..5, rows 3..7 */
    CHECK_INT(ryouiki_hit(&s, 2, 3), 1);                  /* top-left corner in */
    CHECK_INT(ryouiki_hit(&s, 5, 7), 1);                  /* last cell in */
    CHECK_INT(ryouiki_hit(&s, 6, 7), RYOUIKI_ID_NONE);    /* x + w out */
    CHECK_INT(ryouiki_hit(&s, 5, 8), RYOUIKI_ID_NONE);    /* y + h out */
    CHECK_INT(ryouiki_hit(&s, 6, 8), RYOUIKI_ID_NONE);    /* corner out */
    CHECK_INT(ryouiki_hit(&s, 1, 3), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 2, 2), RYOUIKI_ID_NONE);
}

/* 4. a 1x1 region contains exactly one cell */
TEST(single_cell)
{
    T_STORE(s, 2);
    int c;
    int r;
    int hits = 0;
    ryouiki_add(&s, 3, 4, 4, 1, 1);
    for (r = 0; r < 9; r++) {
        for (c = 0; c < 9; c++) {
            if (ryouiki_hit(&s, c, r) == 3) {
                hits++;
                CHECK(c == 4 && r == 4);
            }
        }
    }
    CHECK_INT(hits, 1);
}

/* 5. adjacent regions share an edge with no gap and no overlap */
TEST(adjacent_regions_tile)
{
    T_STORE(s, 4);
    int row;
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 10, 0, 10, 10);
    ryouiki_add(&s, 3, 0, 10, 20, 5);
    for (row = 0; row < 15; row++) {
        CHECK_INT(ryouiki_hit(&s, 9, row), row < 10 ? 1 : 3);
        CHECK_INT(ryouiki_hit(&s, 10, row), row < 10 ? 2 : 3);
    }
    CHECK_INT(ryouiki_hit(&s, 19, 14), 3);
    CHECK_INT(ryouiki_hit(&s, 20, 14), RYOUIKI_ID_NONE);
}

/* 6. empty store always misses */
TEST(empty_store_misses)
{
    T_STORE(s, 4);
    CHECK_INT(ryouiki_hit(&s, 0, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, -1, -1), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, INT_MAX, INT_MIN), RYOUIKI_ID_NONE);
}

/* 7. negative points work and do not wrap around */
TEST(negative_points)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    CHECK_INT(ryouiki_hit(&s, -1, 5), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 5, -1), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, -1, -1), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, INT_MIN, INT_MIN), RYOUIKI_ID_NONE);
}

/* 8. wide and tall slivers: only one axis is thin */
TEST(thin_slivers)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 5, 100, 1); /* a row */
    ryouiki_add(&s, 2, 50, 0, 1, 100); /* a column */
    CHECK_INT(ryouiki_hit(&s, 99, 5), 1);
    CHECK_INT(ryouiki_hit(&s, 99, 6), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 50, 99), 2);
    CHECK_INT(ryouiki_hit(&s, 51, 99), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 50, 5), 2); /* crossing: later one wins */
}

/* 9. hit is a pure query: repeated calls give the same answer, store unchanged */
TEST(hit_is_pure)
{
    T_STORE(s, 4);
    RyouikiRegion before[4];
    int i;
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    ryouiki_add(&s, 2, 3, 3, 5, 5);
    memcpy(before, s_mem, sizeof before);
    for (i = 0; i < 3; i++) {
        CHECK_INT(ryouiki_hit(&s, 4, 4), 2);
        CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
    }
    CHECK_INT(ryouiki_count(&s), 2);
    CHECK(memcmp(before, s_mem, sizeof(RyouikiRegion) * 2) == 0);
}

/* 10. a miss after clear, a hit after re-add */
TEST(hit_follows_registry_state)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_hit(&s, 1, 1), RYOUIKI_ID_NONE);
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
}

static const TCase cases[] = {
    T_CASE(inside_hits),
    T_CASE(outside_misses),
    T_CASE(half_open_edges),
    T_CASE(single_cell),
    T_CASE(adjacent_regions_tile),
    T_CASE(empty_store_misses),
    T_CASE(negative_points),
    T_CASE(thin_slivers),
    T_CASE(hit_is_pure),
    T_CASE(hit_follows_registry_state),
};
TEST_MAIN(cases)
