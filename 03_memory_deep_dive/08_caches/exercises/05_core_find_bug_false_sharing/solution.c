/*
 * Solution 05 - Find the bug: two cores, one cache line
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

#define CACHE_LINE 64u

/* One line per writer, and one for the read-mostly data, so no core's writes invalidate a line
 * the other core uses. The cost is 192 bytes instead of 12. */
typedef struct {
    alignas(CACHE_LINE) uint32_t core0_samples; /* written only by core 0 */
    alignas(CACHE_LINE) uint32_t core1_samples; /* written only by core 1 */
    alignas(CACHE_LINE) uint32_t rate_limit;    /* read by both, written at configuration time */
} hub_stats_t;

_Static_assert(sizeof(hub_stats_t) == 3u * CACHE_LINE, "three lines");

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* ---- a two-core coherence model: per line, who holds it modified (-1: nobody) ---- */
#define MAX_LINES 8
static int g_owner[MAX_LINES];
static unsigned g_transfers;

static unsigned line_of(size_t offset) { return (unsigned)(offset / CACHE_LINE); }

static void core_read(int core, size_t offset) {
    const unsigned l = line_of(offset);
    if (g_owner[l] >= 0 && g_owner[l] != core) {
        g_transfers++;  /* fetch the modified line from the other core */
        g_owner[l] = -1; /* now shared, clean */
    }
}

static void core_write(int core, size_t offset) {
    const unsigned l = line_of(offset);
    if (g_owner[l] != core) {
        g_transfers++; /* gain exclusive ownership, invalidating other copies */
        g_owner[l] = core;
    }
}

static unsigned run_both_loops(unsigned iterations) {
    for (int i = 0; i < MAX_LINES; i++) {
        g_owner[i] = -1;
    }
    g_transfers = 0;
    for (unsigned i = 0; i < iterations; i++) {
        core_read(0, offsetof(hub_stats_t, rate_limit));
        core_write(0, offsetof(hub_stats_t, core0_samples));
        core_read(1, offsetof(hub_stats_t, rate_limit));
        core_write(1, offsetof(hub_stats_t, core1_samples));
    }
    return g_transfers;
}

static void test_layout_is_still_the_same_struct(void) {
    hub_stats_t s = {0};
    s.core0_samples = 1u;
    s.core1_samples = 2u;
    s.rate_limit = 3u;
    check_eq((uintmax_t)(s.core0_samples + s.core1_samples + s.rate_limit), 6u, __LINE__);
    check(sizeof(hub_stats_t) < 256u, __LINE__);
    check(offsetof(hub_stats_t, core1_samples) / CACHE_LINE < MAX_LINES, __LINE__);
    check(offsetof(hub_stats_t, rate_limit) / CACHE_LINE < MAX_LINES, __LINE__);
}

static void test_no_line_ping_pong(void) {
    /* Each core's first write to its own line is unavoidable: 2 transfers in total. */
    check_eq((uintmax_t)run_both_loops(1000), 2u, __LINE__);
}

int main(void) {
    run("layout is still the same struct", test_layout_is_still_the_same_struct);
    run("no line ping pong", test_no_line_ping_pong);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
