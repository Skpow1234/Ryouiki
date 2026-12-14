/* Feature: overlap policy. Later registration is on top (z-order = registration
   order); the id value, size and position play no role. */
#include "test_util.h"

/* 1. of two overlapping regions the later one wins in the overlap */
TEST(later_registration_wins)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 5, 5, 10, 10);
    CHECK_INT(ryouiki_hit(&s, 7, 7), 2);   /* overlap */
    CHECK_INT(ryouiki_hit(&s, 2, 2), 1);   /* only the first */
    CHECK_INT(ryouiki_hit(&s, 12, 12), 2); /* only the second */
}

/* 2. the id value does not matter: a smaller id registered later still wins */
TEST(id_value_is_irrelevant)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 900, 0, 0, 10, 10);
    ryouiki_add(&s, 3, 0, 0, 10, 10);
    CHECK_INT(ryouiki_hit(&s, 4, 4), 3);
    ryouiki_clear(&s);
    ryouiki_add(&s, 3, 0, 0, 10, 10);
    ryouiki_add(&s, 900, 0, 0, 10, 10);
    CHECK_INT(ryouiki_hit(&s, 4, 4), 900);
}

/* 3. three layers: the newest wins; peeling layers off reveals the ones below */
TEST(three_layers_peel)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 20, 20);
    ryouiki_add(&s, 2, 5, 5, 10, 10);
    ryouiki_add(&s, 3, 8, 8, 4, 4);
    CHECK_INT(ryouiki_hit(&s, 9, 9), 3);
    CHECK_INT(ryouiki_hit(&s, 6, 6), 2);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 1);
    ryouiki_remove(&s, 3);
    CHECK_INT(ryouiki_hit(&s, 9, 9), 2);
    ryouiki_remove(&s, 2);
    CHECK_INT(ryouiki_hit(&s, 9, 9), 1);
}

/* 4. a small region added before a big one is hidden by it (no "smallest wins") */
TEST(big_later_hides_small_earlier)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 5, 5, 2, 2);
    ryouiki_add(&s, 2, 0, 0, 20, 20);
    CHECK_INT(ryouiki_hit(&s, 5, 5), 2);
    CHECK_INT(ryouiki_hit(&s, 6, 6), 2);
}

/* 5. identical rectangles: exactly the newest answers, every time */
TEST(identical_rects_newest_wins)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 3, 3, 4, 4);
    ryouiki_add(&s, 2, 3, 3, 4, 4);
    ryouiki_add(&s, 3, 3, 3, 4, 4);
    CHECK_INT(ryouiki_hit(&s, 3, 3), 3);
    CHECK_INT(ryouiki_hit(&s, 6, 6), 3);
    CHECK_INT(ryouiki_hit(&s, 7, 7), RYOUIKI_ID_NONE);
}

/* 6. touching only at a half-open edge is not an overlap */
TEST(edge_contact_is_not_overlap)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 2, 10, 0, 5, 5); /* registered first */
    ryouiki_add(&s, 1, 0, 0, 10, 5); /* later, ends at x = 10 (excluded) */
    CHECK_INT(ryouiki_hit(&s, 9, 2), 1);
    CHECK_INT(ryouiki_hit(&s, 10, 2), 2);
}

/* 7. a lower region stays reachable outside the upper one's rectangle */
TEST(lower_region_visible_around_upper)
{
    T_STORE(s, 4);
    int c;
    ryouiki_add(&s, 1, 0, 0, 5, 1);
    ryouiki_add(&s, 2, 2, 0, 1, 1);
    for (c = 0; c < 5; c++) {
        CHECK_INT(ryouiki_hit(&s, c, 0), c == 2 ? 2 : 1);
    }
}

/* 8. a re-registered (removed + added) region moves to the top */
TEST(reregistration_moves_to_top)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 0, 0, 10, 10);
    ryouiki_add(&s, 3, 0, 0, 10, 10);
    ryouiki_remove(&s, 1);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    CHECK_INT(ryouiki_hit(&s, 0, 0), 1);
    ryouiki_remove(&s, 1);
    CHECK_INT(ryouiki_hit(&s, 0, 0), 3);
}

/* 9. a rejected add (duplicate) does not change the z-order */
TEST(rejected_add_keeps_order)
{
    T_STORE(s, 4);
    ryouiki_add(&s, 1, 0, 0, 10, 10);
    ryouiki_add(&s, 2, 0, 0, 10, 10);
    CHECK_INT(ryouiki_add(&s, 1, 0, 0, 10, 10), RYOUIKI_ERR_DUPLICATE);
    CHECK_INT(ryouiki_hit(&s, 1, 1), 2);
}

/* 10. the policy is deterministic: same operations, same answers */
TEST(policy_is_deterministic)
{
    int run;
    RyouikiId first[16] = { 0 };
    for (run = 0; run < 2; run++) {
        T_STORE(s, 4);
        int i;
        ryouiki_add(&s, 1, 0, 0, 8, 8);
        ryouiki_add(&s, 2, 4, 4, 8, 8);
        ryouiki_add(&s, 3, 2, 2, 8, 8);
        for (i = 0; i < 16; i++) {
            RyouikiId id = ryouiki_hit(&s, (i * 3) % 13, (i * 5) % 13);
            if (run == 0) {
                first[i] = id;
            } else {
                CHECK_INT(id, first[i]);
            }
        }
    }
}

static const TCase cases[] = {
    T_CASE(later_registration_wins),
    T_CASE(id_value_is_irrelevant),
    T_CASE(three_layers_peel),
    T_CASE(big_later_hides_small_earlier),
    T_CASE(identical_rects_newest_wins),
    T_CASE(edge_contact_is_not_overlap),
    T_CASE(lower_region_visible_around_upper),
    T_CASE(reregistration_moves_to_top),
    T_CASE(rejected_add_keeps_order),
    T_CASE(policy_is_deterministic),
};
TEST_MAIN(cases)
