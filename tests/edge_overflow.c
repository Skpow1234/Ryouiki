/* Feature: integer edges. x + w and y + h must fit in int (add rejects
   otherwise); hit never overflows for any int point. */
#include "test_util.h"

/* 1. the right edge may be exactly INT_MAX; the last hittable column is INT_MAX-1 */
TEST(right_edge_at_int_max)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 1, INT_MAX - 10, 0, 10, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 10, 0), 1);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 1, 0), 1);
    CHECK_INT(ryouiki_hit(&s, INT_MAX, 0), RYOUIKI_ID_NONE); /* x + w excluded */
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 11, 0), RYOUIKI_ID_NONE);
}

/* 2. x + w overflow is rejected, nothing is stored */
TEST(x_plus_w_overflow_rejected)
{
    T_STORE(s, 4);
    CHECK_INT(ryouiki_add(&s, 1, INT_MAX - 9, 0, 10 + 1, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, INT_MAX, 0, 1, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 1, 0, INT_MAX, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, INT_MAX, 0, INT_MAX, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_add(&s, 1, INT_MAX - 1, 0, 1, 1), RYOUIKI_OK); /* just fits */
}

/* 3. y + h overflow is rejected the same way */
TEST(y_plus_h_overflow_rejected)
{
    T_STORE(s, 4);
    CHECK_INT(ryouiki_add(&s, 1, 0, INT_MAX - 9, 1, 11), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, INT_MAX, 1, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, 2, 1, INT_MAX), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_add(&s, 1, 0, INT_MAX - 1, 1, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 0, INT_MAX - 1), 1);
    CHECK_INT(ryouiki_hit(&s, 0, INT_MAX), RYOUIKI_ID_NONE);
}

/* 4. the largest sizes that still fit: w = INT_MAX at x = 0, spanning all non-negative cols */
TEST(max_width_from_zero)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, INT_MAX, INT_MAX), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 0, 0), 1);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 1, INT_MAX - 1), 1);
    CHECK_INT(ryouiki_hit(&s, INT_MAX, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, -1, 0), RYOUIKI_ID_NONE);
}

/* 5. INT_MIN origin: a region reaching up to -1 is valid, hit works at INT_MIN */
TEST(int_min_origin)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 1, INT_MIN, INT_MIN, INT_MAX, INT_MAX), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, INT_MIN, INT_MIN), 1);
    CHECK_INT(ryouiki_hit(&s, -2, -2), 1);
    CHECK_INT(ryouiki_hit(&s, -1, -2), RYOUIKI_ID_NONE); /* x + w = -1 excluded */
    CHECK_INT(ryouiki_hit(&s, 0, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, INT_MAX, INT_MAX), RYOUIKI_ID_NONE);
}

/* 6. a region that straddles zero from INT_MIN is accepted with the largest legal width */
TEST(wide_region_across_zero)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 1, -1000, -1000, INT_MAX, 2000), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 1001, 0), 1);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 1000, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, -1000, 999), 1);
    CHECK_INT(ryouiki_hit(&s, -1000, 1000), RYOUIKI_ID_NONE);
}

/* 7. extreme probe points never misbehave on a normal region */
TEST(extreme_points_miss)
{
    T_STORE(s, 2);
    ryouiki_add(&s, 1, 0, 0, 80, 24);
    CHECK_INT(ryouiki_hit(&s, INT_MAX, INT_MAX), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, INT_MIN, INT_MIN), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, INT_MAX, 0), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 0, INT_MIN), RYOUIKI_ID_NONE);
}

/* 8. rejected-for-overflow ids are not consumed and not stored */
TEST(overflow_reject_keeps_id_free)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 4, INT_MAX, INT_MAX, INT_MAX, INT_MAX), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_get(&s, 4, &(RyouikiRegion){ 0 }), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_add(&s, 4, 0, 0, 1, 1), RYOUIKI_OK);
}

/* 9. negative x with a large width cannot overflow and is accepted */
TEST(negative_x_large_width)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 1, -5, -5, INT_MAX, INT_MAX), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 6, INT_MAX - 6), 1);
    CHECK_INT(ryouiki_hit(&s, INT_MAX - 5, 0), RYOUIKI_ID_NONE);
}

static const TCase cases[] = {
    T_CASE(right_edge_at_int_max),
    T_CASE(x_plus_w_overflow_rejected),
    T_CASE(y_plus_h_overflow_rejected),
    T_CASE(max_width_from_zero),
    T_CASE(int_min_origin),
    T_CASE(wide_region_across_zero),
    T_CASE(extreme_points_miss),
    T_CASE(overflow_reject_keeps_id_free),
    T_CASE(negative_x_large_width),
};
TEST_MAIN(cases)
