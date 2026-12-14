/* Feature: ryouiki_add / ryouiki_init / ryouiki_count / ryouiki_get (happy paths). */
#include "test_util.h"

/* 1. init binds storage and starts empty */
TEST(init_starts_empty)
{
    RyouikiRegion mem[4];
    RyouikiStore s;
    CHECK_INT(ryouiki_init(&s, mem, 4), RYOUIKI_OK);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_hit(&s, 0, 0), RYOUIKI_ID_NONE);
}

/* 2. one region is stored exactly as given */
TEST(add_single_region)
{
    T_STORE(s, 4);
    CHECK_INT(ryouiki_add(&s, 7, 3, 4, 10, 20), RYOUIKI_OK);
    CHECK_INT(ryouiki_count(&s), 1);
    CHECK(t_region_is(&s, 7, 3, 4, 10, 20));
}

/* 3. several regions: all retrievable, count tracks, ids are independent */
TEST(add_several_regions)
{
    T_STORE(s, 8);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 80, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 2, 0, 1, 30, 20), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 3, 30, 1, 50, 20), RYOUIKI_OK);
    CHECK_INT(ryouiki_count(&s), 3);
    CHECK(t_region_is(&s, 1, 0, 0, 80, 1));
    CHECK(t_region_is(&s, 2, 0, 1, 30, 20));
    CHECK(t_region_is(&s, 3, 30, 1, 50, 20));
}

/* 4. negative origins (partly off-screen regions) are accepted */
TEST(add_negative_origin)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 1, -5, -3, 10, 10), RYOUIKI_OK);
    CHECK(t_region_is(&s, 1, -5, -3, 10, 10));
    CHECK_INT(ryouiki_hit(&s, -5, -3), 1);
    CHECK_INT(ryouiki_hit(&s, 4, 6), 1);
    CHECK_INT(ryouiki_hit(&s, 5, 6), RYOUIKI_ID_NONE);
}

/* 5. smallest region (1x1) and the largest valid id */
TEST(add_minimum_size_and_max_id)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, UINT32_MAX, 9, 9, 1, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 9, 9), UINT32_MAX);
    CHECK_INT(ryouiki_hit(&s, 10, 9), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 9, 10), RYOUIKI_ID_NONE);
}

/* 6. filling exactly to capacity succeeds */
TEST(add_fills_to_capacity)
{
    T_STORE(s, 3);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 2, 1, 0, 1, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 3, 2, 0, 1, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_count(&s), 3);
    CHECK_INT(ryouiki_hit(&s, 2, 0), 3);
}

/* 7. get reports unknown ids and does not touch the output */
TEST(get_unknown_leaves_output)
{
    T_STORE(s, 2);
    RyouikiRegion out;
    memset(&out, 0xAB, sizeof out);
    ryouiki_add(&s, 1, 0, 0, 2, 2);
    CHECK_INT(ryouiki_get(&s, 2, &out), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_get(&s, 0, &out), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(out.id, 0xABABABABu);
    CHECK_INT(ryouiki_get(&s, 1, &out), RYOUIKI_OK);
    CHECK_INT(out.w, 2);
}

/* 8. adding after the store was bound to a different array re-binds cleanly */
TEST(reinit_rebinds_storage)
{
    RyouikiRegion a[2];
    RyouikiRegion b[5];
    RyouikiStore s;
    ryouiki_init(&s, a, 2);
    ryouiki_add(&s, 1, 0, 0, 1, 1);
    CHECK_INT(ryouiki_init(&s, b, 5), RYOUIKI_OK);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(s.capacity, 5);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_OK);
    CHECK_INT(b[0].id, 1);
}

static const TCase cases[] = {
    T_CASE(init_starts_empty),
    T_CASE(add_single_region),
    T_CASE(add_several_regions),
    T_CASE(add_negative_origin),
    T_CASE(add_minimum_size_and_max_id),
    T_CASE(add_fills_to_capacity),
    T_CASE(get_unknown_leaves_output),
    T_CASE(reinit_rebinds_storage),
};
TEST_MAIN(cases)
