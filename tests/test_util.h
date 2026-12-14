/* Tiny self-written test helper (no external framework).

   A test file defines cases with TEST(name) { ... }, lists them in a table
   and ends with `TEST_MAIN(table)`. Run with no argument to run every case,
   or with a case name to run just that one (CMake registers one CTest entry
   per TEST(...) line). */
#ifndef RYOUIKI_TEST_UTIL_H
#define RYOUIKI_TEST_UTIL_H

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ryouiki/ryouiki.h"

static int t_checks = 0;
static int t_failures = 0;

#define T_FAIL(...)                                                          \
    do {                                                                     \
        t_failures++;                                                        \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                 \
        fprintf(stderr, __VA_ARGS__);                                        \
        fputc('\n', stderr);                                                 \
    } while (0)

#define CHECK(cond)                                                          \
    do {                                                                     \
        t_checks++;                                                          \
        if (!(cond)) {                                                       \
            T_FAIL("check failed: %s", #cond);                               \
        }                                                                    \
    } while (0)

/* Integers compared as long long (ids, status codes, coordinates, counts). */
#define CHECK_INT(actual, expected)                                          \
    do {                                                                     \
        long long t_a_ = (long long)(actual);                                \
        long long t_e_ = (long long)(expected);                              \
        t_checks++;                                                          \
        if (t_a_ != t_e_) {                                                  \
            T_FAIL("%s: got %lld, expected %lld", #actual, t_a_, t_e_);      \
        }                                                                    \
    } while (0)

/* Store with its own backing array of N regions (N is a compile-time size). */
#define T_STORE(name, n)                                                     \
    RyouikiRegion name##_mem[n];                                             \
    RyouikiStore name;                                                       \
    ryouiki_init(&name, name##_mem, (n))

/* True if the region exists and has exactly this rectangle. */
static inline int t_region_is(const RyouikiStore *s, RyouikiId id, int x, int y, int w,
                              int h)
{
    RyouikiRegion r;
    if (ryouiki_get(s, id, &r) != RYOUIKI_OK) {
        return 0;
    }
    return r.id == id && r.x == x && r.y == y && r.w == w && r.h == h;
}

/* Deterministic xorshift64* PRNG (fixed seeds make failures reproducible). */
static inline uint64_t t_rng_next(uint64_t *state)
{
    uint64_t x = *state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return x * 2685821657736338717ULL;
}

/* Uniform-ish int in [lo, hi] (modulo bias is irrelevant for tests). */
static inline int t_rng_range(uint64_t *state, int lo, int hi)
{
    uint64_t span = (uint64_t)((int64_t)hi - (int64_t)lo + 1);
    return (int)((int64_t)lo + (int64_t)(t_rng_next(state) % span));
}

typedef struct {
    const char *name;
    void (*fn)(void);
} TCase;

#define TEST(name) static void test_##name(void)
#define T_CASE(name) { #name, test_##name }

static inline int t_run(const TCase *cases, size_t n, int argc, char **argv)
{
    size_t i;
    int ran = 0;
    for (i = 0; i < n; i++) {
        int before;
        if (argc > 1 && strcmp(argv[1], cases[i].name) != 0) {
            continue;
        }
        before = t_failures;
        cases[i].fn();
        ran++;
        printf("case %s: %s\n", cases[i].name, t_failures == before ? "ok" : "FAILED");
    }
    if (ran == 0) {
        fprintf(stderr, "no such case: %s\n", argc > 1 ? argv[1] : "(none)");
        return 2;
    }
    if (t_failures != 0) {
        fprintf(stderr, "%d of %d checks FAILED\n", t_failures, t_checks);
        return 1;
    }
    printf("%d case(s), %d checks passed\n", ran, t_checks);
    return 0;
}

#define TEST_MAIN(table)                                                     \
    int main(int argc, char **argv)                                          \
    {                                                                        \
        return t_run(table, sizeof(table) / sizeof((table)[0]), argc, argv); \
    }

#endif /* RYOUIKI_TEST_UTIL_H */
