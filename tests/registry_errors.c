/* Feature: error paths: NULL, reserved id, duplicates, capacity exhaustion,
   invalid sizes. Every rejected call must leave the store unchanged. */
#include "test_util.h"

/* 1. NULL store everywhere: no crash, documented results */
TEST(null_store_everywhere)
{
    RyouikiRegion out;
    CHECK_INT(ryouiki_add(NULL, 1, 0, 0, 1, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_remove(NULL, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_get(NULL, 1, &out), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(NULL), 0);
    CHECK_INT(ryouiki_hit(NULL, 0, 0), RYOUIKI_ID_NONE);
    ryouiki_clear(NULL);
    CHECK_INT(ryouiki_init(NULL, &out, 1), RYOUIKI_ERR_INVALID);
}

/* 2. id 0 is reserved: it can never be registered */
TEST(id_zero_rejected)
{
    T_STORE(s, 2);
    CHECK_INT(ryouiki_add(&s, 0, 0, 0, 5, 5), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_hit(&s, 1, 1), RYOUIKI_ID_NONE);
}

/* 3. duplicate id is rejected, the original region is kept untouched */
TEST(duplicate_id_rejected)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 5, 0, 0, 4, 4);
    CHECK_INT(ryouiki_add(&s, 5, 10, 10, 2, 2), RYOUIKI_ERR_DUPLICATE);
    CHECK_INT(ryouiki_count(&s), 1);
    CHECK(t_region_is(&s, 5, 0, 0, 4, 4));
    CHECK_INT(ryouiki_hit(&s, 10, 10), RYOUIKI_ID_NONE);
}

/* 4. capacity exhaustion: FULL, store unchanged, no write past the array */
TEST(capacity_exhausted)
{
    RyouikiRegion mem[3];
    RyouikiStore s;
    RyouikiRegion guard[1];
    memset(guard, 0, sizeof guard);
    ryouiki_init(&s, mem, 2);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 2, 1, 0, 1, 1), RYOUIKI_OK);
    memset(&mem[2], 0x5A, sizeof mem[2]);
    CHECK_INT(ryouiki_add(&s, 3, 2, 0, 1, 1), RYOUIKI_ERR_FULL);
    CHECK_INT(ryouiki_count(&s), 2);
    CHECK_INT(mem[2].id, 0x5A5A5A5Au); /* slot beyond capacity untouched */
    CHECK_INT(guard[0].id, 0);
}

/* 5. zero capacity: valid store (NULL storage allowed), every add is FULL */
TEST(zero_capacity_store)
{
    RyouikiStore s;
    CHECK_INT(ryouiki_init(&s, NULL, 0), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_ERR_FULL);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_hit(&s, 0, 0), RYOUIKI_ID_NONE);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_ERR_NOT_FOUND);
}

/* 6. init rejects NULL storage with capacity > 0 and leaves the store alone */
TEST(init_invalid_args)
{
    RyouikiRegion mem[2];
    RyouikiStore s;
    ryouiki_init(&s, mem, 2);
    ryouiki_add(&s, 1, 0, 0, 1, 1);
    CHECK_INT(ryouiki_init(&s, NULL, 2), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(&s), 1);
    CHECK(s.regions == mem);
    CHECK_INT(s.capacity, 2);
}

/* 7. a zero-initialized store is safe: capacity 0, every add FULL */
TEST(zero_initialized_store)
{
    RyouikiStore s;
    memset(&s, 0, sizeof s);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_ERR_FULL);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_hit(&s, 0, 0), RYOUIKI_ID_NONE);
}

/* 8. zero and negative sizes are rejected (an empty rect could never be hit) */
TEST(non_positive_sizes_rejected)
{
    T_STORE(s, 4);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 0, 5), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 5, 0), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 0, 0), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, -1, 5), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 5, -1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, INT_MIN, INT_MIN), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_OK); /* id was not consumed */
}

/* 9. get with a NULL out pointer is rejected even for a known id */
TEST(get_null_out)
{
    T_STORE(s, 2);
    ryouiki_add(&s, 1, 0, 0, 1, 1);
    CHECK_INT(ryouiki_get(&s, 1, NULL), RYOUIKI_ERR_INVALID);
}

/* 10. check order: INVALID beats DUPLICATE beats FULL */
TEST(error_precedence)
{
    T_STORE(s, 1);
    ryouiki_add(&s, 1, 0, 0, 1, 1); /* now full */
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 1, 1), RYOUIKI_ERR_DUPLICATE);
    CHECK_INT(ryouiki_add(&s, 2, 0, 0, 1, 1), RYOUIKI_ERR_FULL);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 0, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_add(&s, 0, 0, 0, 1, 1), RYOUIKI_ERR_INVALID);
    CHECK_INT(ryouiki_count(&s), 1);
}

/* 11. after errors the store keeps working normally */
TEST(recovers_after_errors)
{
    T_STORE(s, 2);
    ryouiki_add(&s, 0, 0, 0, 1, 1);
    ryouiki_add(&s, 1, 0, 0, -1, 1);
    ryouiki_remove(&s, 42);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 3, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 1, 9, 9, 3, 3), RYOUIKI_ERR_DUPLICATE);
    CHECK_INT(ryouiki_add(&s, 2, 5, 5, 3, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
    CHECK_INT(ryouiki_hit(&s, 6, 6), 2);
}

static const TCase cases[] = {
    T_CASE(null_store_everywhere),
    T_CASE(id_zero_rejected),
    T_CASE(duplicate_id_rejected),
    T_CASE(capacity_exhausted),
    T_CASE(zero_capacity_store),
    T_CASE(init_invalid_args),
    T_CASE(zero_initialized_store),
    T_CASE(non_positive_sizes_rejected),
    T_CASE(get_null_out),
    T_CASE(error_precedence),
    T_CASE(recovers_after_errors),
};
TEST_MAIN(cases)
