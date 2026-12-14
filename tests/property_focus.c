/* Feature: randomized property tests with fixed seeds. The real store is driven
   by random add/remove/set_focus/next/prev/clear sequences and compared, after
   every operation, with a brute-force reference model of the focus order that
   keeps its own list of ids and its own expected event log. Same seed => same
   run, so a failure is reproducible. */
#include "focus_log.h"

#define MODEL_MAX 16
#define ID_SPAN 12 /* ids 1..ID_SPAN, more than the capacity: FULL happens */

typedef struct {
    RyouikiId ids[MODEL_MAX]; /* focus order = registration order */
    size_t n;
    size_t cap;
    RyouikiId focus;
    LogEntry ev[4];
    int nev;
} Model;

static size_t m_find(const Model *m, RyouikiId id)
{
    size_t i;
    for (i = 0; i < m->n; i++) {
        if (m->ids[i] == id) {
            return i;
        }
    }
    return m->n;
}

static void m_move(Model *m, RyouikiId to)
{
    if (to == m->focus) {
        return;
    }
    if (m->focus != 0) {
        m->ev[m->nev].event = RYOUIKI_FOCUS_BLUR;
        m->ev[m->nev++].id = m->focus;
    }
    if (to != 0) {
        m->ev[m->nev].event = RYOUIKI_FOCUS_GAIN;
        m->ev[m->nev++].id = to;
    }
    m->focus = to;
}

static int m_add(Model *m, RyouikiId id)
{
    if (m_find(m, id) != m->n) {
        return RYOUIKI_ERR_DUPLICATE;
    }
    if (m->n >= m->cap) {
        return RYOUIKI_ERR_FULL;
    }
    m->ids[m->n++] = id;
    return RYOUIKI_OK;
}

static int m_remove(Model *m, RyouikiId id)
{
    size_t pos = m_find(m, id);
    size_t i;
    if (pos == m->n) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    for (i = pos; i + 1 < m->n; i++) {
        m->ids[i] = m->ids[i + 1];
    }
    m->n--;
    if (m->focus == id) {
        /* successor = the id now sitting where the removed one was */
        m_move(m, m->n == 0 ? 0 : m->ids[pos < m->n ? pos : 0]);
    }
    return RYOUIKI_OK;
}

static int m_set_focus(Model *m, RyouikiId id)
{
    if (id != 0 && m_find(m, id) == m->n) {
        return RYOUIKI_ERR_NOT_FOUND;
    }
    m_move(m, id);
    return RYOUIKI_OK;
}

static RyouikiId m_step(Model *m, int dir)
{
    if (m->n == 0) {
        return 0;
    }
    if (m->focus == 0) {
        m_move(m, dir > 0 ? m->ids[0] : m->ids[m->n - 1]);
    } else {
        long long pos = (long long)m_find(m, m->focus) + dir;
        long long n = (long long)m->n;
        pos = ((pos % n) + n) % n;
        m_move(m, m->ids[pos]);
    }
    return m->focus;
}

static void m_clear(Model *m)
{
    m->n = 0;
    m_move(m, 0);
}

static void run_seed(uint64_t seed, int steps)
{
    T_STORE(s, 8);
    Model m;
    Log log;
    uint64_t rng = seed;
    int step;

    memset(&m, 0, sizeof m);
    m.cap = 8;
    log_attach(&s, &log);

    for (step = 0; step < steps; step++) {
        int op = t_rng_range(&rng, 0, 99);
        RyouikiId id = (RyouikiId)t_rng_range(&rng, 0, ID_SPAN + 1);
        int got = 0;
        int want = 0;
        RyouikiId got_id = 0;
        RyouikiId want_id = 0;
        int is_id_op = 0;
        int i;

        log.n = 0;
        m.nev = 0;
        if (op < 30) {
            got = ryouiki_add(&s, id, (int)id * 3, 0, 2, 1);
            want = id == 0 ? RYOUIKI_ERR_INVALID : m_add(&m, id);
        } else if (op < 45) {
            got = ryouiki_remove(&s, id);
            want = m_remove(&m, id);
        } else if (op < 60) {
            got = ryouiki_set_focus(&s, id);
            want = m_set_focus(&m, id);
        } else if (op < 80) {
            is_id_op = 1;
            got_id = ryouiki_focus_next(&s);
            want_id = m_step(&m, 1);
        } else if (op < 98) {
            is_id_op = 1;
            got_id = ryouiki_focus_prev(&s);
            want_id = m_step(&m, -1);
        } else {
            ryouiki_clear(&s);
            m_clear(&m);
        }

        if (is_id_op) {
            CHECK_INT(got_id, want_id);
        } else {
            CHECK_INT(got, want);
        }
        CHECK_INT(ryouiki_count(&s), m.n);
        CHECK_INT(ryouiki_focus(&s), m.focus);
        /* focus is always none or a live region */
        CHECK(ryouiki_focus(&s) == 0 ||
              ryouiki_get(&s, ryouiki_focus(&s), &(RyouikiRegion){ 0 }) == RYOUIKI_OK);
        /* the store keeps exactly the model's order */
        for (i = 0; i < (int)m.n; i++) {
            CHECK_INT(s.regions[i].id, m.ids[i]);
        }
        /* the handler saw exactly the model's events, in order */
        CHECK(log_is(&log, m.nev, m.ev));
        if (t_failures != 0) {
            fprintf(stderr, "  seed %llu, step %d, op %d, id %u\n", (unsigned long long)seed,
                    step, op, (unsigned)id);
            return;
        }
    }
}

/* Each case is a different fixed seed (and run length). */
TEST(seed_1)
{
    run_seed(0x9E3779B97F4A7C15ULL, 3000);
}

TEST(seed_2)
{
    run_seed(0x0123456789ABCDEFULL, 3000);
}

TEST(seed_3)
{
    run_seed(0xDEADBEEFCAFEF00DULL, 3000);
}

TEST(seed_4_short_runs)
{
    uint64_t seed;
    for (seed = 1; seed <= 200; seed++) {
        run_seed(seed * 0x2545F4914F6CDD1DULL, 40);
    }
}

TEST(seed_5_long_run)
{
    run_seed(0xB5297A4D3F84D5B5ULL, 20000);
}

static const TCase cases[] = {
    T_CASE(seed_1),
    T_CASE(seed_2),
    T_CASE(seed_3),
    T_CASE(seed_4_short_runs),
    T_CASE(seed_5_long_run),
};
TEST_MAIN(cases)
