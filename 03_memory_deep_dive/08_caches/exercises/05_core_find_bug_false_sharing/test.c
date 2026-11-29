#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"
#include "hub_stats.h"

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

TEST(layout_is_still_the_same_struct) {
    hub_stats_t s = {0};
    s.core0_samples = 1u;
    s.core1_samples = 2u;
    s.rate_limit = 3u;
    CHECK_EQ(s.core0_samples + s.core1_samples + s.rate_limit, 6u);
    CHECK(sizeof(hub_stats_t) < 256u);
    CHECK(offsetof(hub_stats_t, core1_samples) / CACHE_LINE < MAX_LINES);
    CHECK(offsetof(hub_stats_t, rate_limit) / CACHE_LINE < MAX_LINES);
}

TEST(no_line_ping_pong) {
    /* Each core's first write to its own line is unavoidable: 2 transfers in total. */
    CHECK_EQ(run_both_loops(1000), 2u);
}
