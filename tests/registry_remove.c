/* Feature: ryouiki_remove / ryouiki_clear and id stability. */
#include "test_util.h"

/* 1. remove an existing region */
TEST(remove_existing)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    ryouiki_add(&s, 2, 10, 0, 5, 5);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_count(&s), 1);
    CHECK_INT(ryouiki_hit(&s, 1, 1), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_hit(&s, 11, 1), 2);
}

/* 2. remove an unknown id (and id 0) reports NOT_FOUND and changes nothing */
TEST(remove_unknown)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    CHECK_INT(ryouiki_remove(&s, 9), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_remove(&s, 0), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_count(&s), 1);
    CHECK(t_region_is(&s, 1, 0, 0, 5, 5));
}

/* 3. removing twice: second call is NOT_FOUND */
TEST(remove_twice)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(ryouiki_count(&s), 0);
}

/* 4. removing from the middle keeps the z-order of the rest (stable order) */
TEST(remove_middle_keeps_order)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 0, 0, 10, 10);
    ryouiki_add(&s, 3, 0, 0, 10, 10);
    ryouiki_add(&s, 4, 0, 0, 10, 10);
    CHECK_INT(ryouiki_remove(&s, 2), RYOUIKI_OK);
    CHECK_INT(s.regions[0].id, 1);
    CHECK_INT(s.regions[1].id, 3);
    CHECK_INT(s.regions[2].id, 4);
    CHECK_INT(ryouiki_hit(&s, 5, 5), 4);
    CHECK_INT(ryouiki_remove(&s, 4), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 5, 5), 3);
    CHECK_INT(ryouiki_remove(&s, 3), RYOUIKI_OK);
    CHECK_INT(ryouiki_hit(&s, 5, 5), 1);
}

/* 5. remove frees a slot, and the id can be registered again */
TEST(remove_frees_slot_and_id)
{
    T_STORE(s, 2);
    ryouiki_add(&s, 1, 0, 0, 1, 1);
    ryouiki_add(&s, 2, 1, 0, 1, 1);
    CHECK_INT(ryouiki_add(&s, 3, 2, 0, 1, 1), RYOUIKI_ERR_FULL);
    CHECK_INT(ryouiki_remove(&s, 1), RYOUIKI_OK);
    CHECK_INT(ryouiki_add(&s, 1, 5, 5, 2, 2), RYOUIKI_OK);
    CHECK(t_region_is(&s, 1, 5, 5, 2, 2));
}

/* 6. a re-added id goes on top of the z-order (it is a new registration) */
TEST(readd_goes_on_top)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 0, 0, 10, 10);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 2);
    ryouiki_remove(&s, 1);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
}

/* 7. ids are stable: remove never renames or renumbers the others */
TEST(ids_stable_after_remove)
{
    T_STORE(s, 6);
    ryouiki_add(&s, 100, 0, 0, 2, 2);
    ryouiki_add(&s, 200, 4, 0, 2, 2);
    ryouiki_add(&s, 300, 8, 0, 2, 2);
    ryouiki_remove(&s, 100);
    CHECK(t_region_is(&s, 200, 4, 0, 2, 2));
    CHECK(t_region_is(&s, 300, 8, 0, 2, 2));
    CHECK_INT(ryouiki_hit(&s, 4, 0), 200);
    CHECK_INT(ryouiki_hit(&s, 8, 1), 300);
}

/* 8. clear empties the store; capacity and storage binding are kept */
TEST(clear_empties_store)
{
    T_STORE(s, 3);
    ryouiki_add(&s, 1, 0, 0, 5, 5);
    ryouiki_add(&s, 2, 0, 0, 5, 5);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_count(&s), 0);
    CHECK_INT(ryouiki_hit(&s, 1, 1), RYOUIKI_ID_NONE);
    CHECK_INT(ryouiki_get(&s, 1, &(RyouikiRegion){ 0 }), RYOUIKI_ERR_NOT_FOUND);
    CHECK_INT(s.capacity, 3);
    CHECK(s.regions == s_mem);
}

/* 9. clear is idempotent and safe on an empty store and on NULL */
TEST(clear_idempotent_and_null)
{
    T_STORE(s, 3);
    ryouiki_clear(&s);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_count(&s), 0);
    ryouiki_clear(NULL);
    ryouiki_add(&s, 1, 0, 0, 1, 1);
    ryouiki_clear(&s);
    ryouiki_clear(&s);
    CHECK_INT(ryouiki_count(&s), 0);
}

/* 10. clear-each-frame: ids can be reused and full capacity is available again */
TEST(clear_then_rebuild_each_frame)
{
    T_STORE(s, 3);
    int frame;
    for (frame = 0; frame < 5; frame++) {
        ryouiki_clear(&s);
        CHECK_INT(ryouiki_add(&s, 1, frame, 0, 4, 4), RYOUIKI_OK);
        CHECK_INT(ryouiki_add(&s, 2, frame, 0, 2, 2), RYOUIKI_OK);
        CHECK_INT(ryouiki_add(&s, 3, 100, 100, 1, 1), RYOUIKI_OK);
        CHECK_INT(ryouiki_add(&s, 4, 0, 0, 1, 1), RYOUIKI_ERR_FULL);
        CHECK_INT(ryouiki_hit(&s, frame, 0), 2);
        CHECK_INT(ryouiki_hit(&s, frame + 3, 3), 1);
    }
}

/* 11. remove on a NULL store is rejected */
TEST(remove_null_store)
{
    CHECK_INT(ryouiki_remove(NULL, 1), RYOUIKI_ERR_INVALID);
}

static const TCase cases[] = {
    T_CASE(remove_existing),
    T_CASE(remove_unknown),
    T_CASE(remove_twice),
    T_CASE(remove_middle_keeps_order),
    T_CASE(remove_frees_slot_and_id),
    T_CASE(readd_goes_on_top),
    T_CASE(ids_stable_after_remove),
    T_CASE(clear_empties_store),
    T_CASE(clear_idempotent_and_null),
    T_CASE(clear_then_rebuild_each_frame),
    T_CASE(remove_null_store),
};
TEST_MAIN(cases)
