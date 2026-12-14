/* Feature: randomized property tests with fixed seeds. The real store is driven
   by a random sequence of add/remove/clear/hit operations and compared, after
   every operation, with a brute-force reference model written independently
   (64-bit math, "highest registration sequence number wins" instead of a
   reverse scan). Same seed => same run, so a failure is reproducible. */
#include "test_util.h"

#define MODEL_MAX 64

typedef struct {
    RyouikiId id;
    long long x, y, w, h;
    unsigned long long seq; /* registration sequence number: higher = on top */
} ModelEntry;

typedef struct {
    ModelEntry e[MODEL_MAX];
    size_t n;
    size_t cap;
    unsigned long long next_seq;
} Model;

static size_t model_find(const Model *m, RyouikiId id)
{
    size_t i;
    for (i = 0; i < m->n; i++) {
        if (m->e[i].id == id) {
            return i;
        }
    }
    return m->n;
}

static int model_add(Model *m, RyouikiId id, int x, int y, int w, int h)
{
    ModelEntry *e;
    if (id == 0 || w <= 0 || h <= 0 || (long long)x + w > (long long)INT_MAX ||
        (long long)y + h > (long long)INT_MAX) {
        return RYOUIKI_ERR_INVALID;
    }
    if (model_find(m, id) != m->n) {
        return RYOUIKI_ERR_DUPLICATE;
    }
    if (m->n >= m->cap) {
        return RYOUIKI_ERR_FULL;
    }
    e = &m->e[m->n++];
    e->id = id;
    e->x = x;
    e->y = y;
    e->w = w;
    e->h = h;
    e->seq = m->next_seq++;
    return RYOUIKI_OK;
}

static int model_remove(Model *m, RyouikiId id)
{
    size_t i = model_find(m, id);
    if (i == m->n) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    m->e[i] = m->e[m->n - 1]; /* order is irrelevant: seq carries the z-order */
    m->n--;
    return RYOUIKI_OK;
}

static RyouikiId model_hit(const Model *m, int col, int row)
{
    RyouikiId best = 0;
    unsigned long long best_seq = 0;
    int found = 0;
    size_t i;
    for (i = 0; i < m->n; i++) {
        const ModelEntry *e = &m->e[i];
        if ((long long)col >= e->x && (long long)col < e->x + e->w && (long long)row >= e->y &&
            (long long)row < e->y + e->h && (!found || e->seq > best_seq)) {
            best = e->id;
            best_seq = e->seq;
            found = 1;
        }
    }
    return best;
}

static int pick_coord(uint64_t *rng)
{
    static const int extreme[] = { INT_MIN, INT_MIN + 1, -1, 0, 1, INT_MAX - 1, INT_MAX };
    if (t_rng_range(rng, 0, 7) == 0) {
        return extreme[t_rng_range(rng, 0, 6)];
    }
    return t_rng_range(rng, -6, 26);
}

static int pick_origin(uint64_t *rng)
{
    static const int extreme[] = { INT_MIN, INT_MIN + 3, INT_MAX - 3, INT_MAX - 1, INT_MAX };
    if (t_rng_range(rng, 0, 15) == 0) {
        return extreme[t_rng_range(rng, 0, 4)];
    }
    return t_rng_range(rng, -5, 20);
}

static int pick_size(uint64_t *rng)
{
    static const int extreme[] = { 1, 2, 5, INT_MAX - 1, INT_MAX, INT_MIN };
    if (t_rng_range(rng, 0, 15) == 0) {
        return extreme[t_rng_range(rng, 0, 5)];
    }
    return t_rng_range(rng, -2, 12); /* includes zero and negative sizes */
}

/* Runs `ops` random operations; returns the number of mismatches against the
   model. `*digest` is an FNV-1a hash of every observable result (for replay checks). */
static int run_random(uint64_t seed, int ops, size_t cap, uint64_t *digest)
{
    RyouikiRegion mem[MODEL_MAX];
    RyouikiStore s;
    Model m;
    uint64_t rng = seed;
    uint64_t h = 1469598103934665603ULL;
    int bad = 0;
    int i;

    memset(&m, 0, sizeof m);
    m.cap = cap;
    m.next_seq = 1;
    ryouiki_init(&s, mem, cap);

#define MIX(v)                                                               \
    do {                                                                     \
        h ^= (uint64_t)(uint32_t)(v);                                        \
        h *= 1099511628211ULL;                                               \
    } while (0)

    for (i = 0; i < ops; i++) {
        int op = t_rng_range(&rng, 0, 99);
        if (op < 40) {
            RyouikiId id = (RyouikiId)t_rng_range(&rng, 0, 12);
            int x = pick_origin(&rng);
            int y = pick_origin(&rng);
            int w = pick_size(&rng);
            int hh = pick_size(&rng);
            int want = model_add(&m, id, x, y, w, hh);
            int got = ryouiki_add(&s, id, x, y, w, hh);
            if (want != got) {
                T_FAIL("op %d add(id=%u,%d,%d,%d,%d): got %d want %d", i, (unsigned)id, x, y, w, hh,
                       got, want);
                bad++;
            }
            MIX(got);
        } else if (op < 55) {
            RyouikiId id = (RyouikiId)t_rng_range(&rng, 0, 12);
            int want = model_remove(&m, id);
            int got = ryouiki_remove(&s, id);
            if (want != got) {
                T_FAIL("op %d remove(%u): got %d want %d", i, (unsigned)id, got, want);
                bad++;
            }
            MIX(got);
        } else if (op < 57) {
            ryouiki_clear(&s);
            m.n = 0;
        } else {
            int col = pick_coord(&rng);
            int row = pick_coord(&rng);
            RyouikiId want = model_hit(&m, col, row);
            RyouikiId got = ryouiki_hit(&s, col, row);
            if (want != got) {
                T_FAIL("op %d hit(%d,%d): got %u want %u", i, col, row, (unsigned)got,
                       (unsigned)want);
                bad++;
            }
            MIX(got);
        }
        if (ryouiki_count(&s) != m.n) {
            T_FAIL("op %d count: got %zu want %zu", i, ryouiki_count(&s), m.n);
            bad++;
        }
    }
    /* final state: every model entry is in the store with the same rectangle */
    {
        size_t k;
        for (k = 0; k < m.n; k++) {
            RyouikiRegion r;
            if (ryouiki_get(&s, m.e[k].id, &r) != RYOUIKI_OK || r.x != m.e[k].x ||
                r.y != m.e[k].y || r.w != m.e[k].w || r.h != m.e[k].h) {
                T_FAIL("final get(%u) mismatch", (unsigned)m.e[k].id);
                bad++;
            }
        }
    }
#undef MIX
    *digest = h;
    return bad;
}

/* 1. long random run, roomy store */
TEST(random_ops_match_reference)
{
    uint64_t d;
    CHECK_INT(run_random(0x5EEDC0DEULL, 20000, 32, &d), 0);
}

/* 2. tiny capacity: constantly hits FULL / DUPLICATE paths */
TEST(random_ops_small_capacity)
{
    uint64_t d;
    CHECK_INT(run_random(0xBADC0FFEEULL, 20000, 3, &d), 0);
    CHECK_INT(run_random(0x1234567ULL, 20000, 1, &d), 0);
}

/* 3. many different seeds */
TEST(random_ops_many_seeds)
{
    uint64_t d;
    uint64_t seed;
    int bad = 0;
    for (seed = 1; seed <= 40; seed++) {
        bad += run_random(seed * 0x9E3779B97F4A7C15ULL, 2000, (size_t)(1 + seed % 16), &d);
    }
    CHECK_INT(bad, 0);
}

/* 4. same seed => identical observable behaviour; different seed => different */
TEST(random_run_is_deterministic)
{
    uint64_t a;
    uint64_t b;
    uint64_t c;
    run_random(777, 5000, 16, &a);
    run_random(777, 5000, 16, &b);
    run_random(778, 5000, 16, &c);
    CHECK(a == b);
    CHECK(a != c);
}

/* 5. exhaustive grid: every point of a window against a fixed layout */
TEST(exhaustive_grid_matches_reference)
{
    RyouikiRegion mem[8];
    RyouikiStore s;
    Model m;
    int c;
    int r;
    int bad = 0;
    memset(&m, 0, sizeof m);
    m.cap = 8;
    m.next_seq = 1;
    ryouiki_init(&s, mem, 8);
    {
        static const int rects[][4] = {
            { 0, 0, 12, 6 }, { 4, 2, 10, 8 }, { 2, 5, 3, 3 }, { 10, 0, 1, 12 },
            { -3, -3, 5, 5 }, { 13, 9, 4, 4 }, { 6, 6, 1, 1 },
        };
        size_t i;
        for (i = 0; i < sizeof rects / sizeof rects[0]; i++) {
            RyouikiId id = (RyouikiId)(i + 1);
            CHECK_INT(ryouiki_add(&s, id, rects[i][0], rects[i][1], rects[i][2], rects[i][3]),
                      model_add(&m, id, rects[i][0], rects[i][1], rects[i][2], rects[i][3]));
        }
    }
    for (r = -6; r < 20; r++) {
        for (c = -6; c < 22; c++) {
            if (ryouiki_hit(&s, c, r) != model_hit(&m, c, r)) {
                bad++;
            }
        }
    }
    CHECK_INT(bad, 0);
    /* and again after removing a middle region */
    ryouiki_remove(&s, 2);
    model_remove(&m, 2);
    for (r = -6; r < 20; r++) {
        for (c = -6; c < 22; c++) {
            if (ryouiki_hit(&s, c, r) != model_hit(&m, c, r)) {
                bad++;
            }
        }
    }
    CHECK_INT(bad, 0);
}

static const TCase cases[] = {
    T_CASE(random_ops_match_reference),
    T_CASE(random_ops_small_capacity),
    T_CASE(random_ops_many_seeds),
    T_CASE(random_run_is_deterministic),
    T_CASE(exhaustive_grid_matches_reference),
};
TEST_MAIN(cases)
