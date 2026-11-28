#include "api.h"
#include "emb_test.h"

static stat_counter_t s_stats;
static int s_inconsistent; /* written by the reader thread, read after join */

static void *writer(void *arg) {
    (void)arg;
    for (int i = 0; i < 50000; i++) {
        stat_add(&s_stats, 2); /* total must always be 2 * count */
    }
    return NULL;
}

static void *reader(void *arg) {
    (void)arg;
    for (int i = 0; i < 20000; i++) {
        uint64_t c;
        int64_t t;
        stat_snapshot(&s_stats, &c, &t);
        if (t != 2 * (int64_t)c) {
            s_inconsistent = 1;
        }
    }
    return NULL;
}

TEST(concurrent_adds_are_exact_and_snapshots_consistent) {
    REQUIRE(stat_init(&s_stats) == 0);
    pthread_t w[4];
    pthread_t r;
    for (int i = 0; i < 4; i++) {
        pthread_create(&w[i], NULL, writer, NULL);
    }
    pthread_create(&r, NULL, reader, NULL);
    for (int i = 0; i < 4; i++) {
        pthread_join(w[i], NULL);
    }
    pthread_join(r, NULL);
    uint64_t c;
    int64_t t;
    stat_snapshot(&s_stats, &c, &t);
    CHECK_EQ(c, 200000u);
    CHECK_EQ(t, 400000);
    CHECK(!s_inconsistent);
    stat_destroy(&s_stats);
}
