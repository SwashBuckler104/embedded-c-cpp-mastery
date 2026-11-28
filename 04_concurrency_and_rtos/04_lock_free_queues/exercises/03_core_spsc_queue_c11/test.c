#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#include "api.h"
#include "emb_test.h"

/* An unimplemented queue makes the producer spin forever: fail, don't hang. */
__attribute__((constructor)) static void arm_watchdog(void) { alarm(30); }

static spsc_t s_q;
enum { N = 500000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint32_t v = 1; v <= N; v++) {
        while (!spsc_push(&s_q, v)) {
            sched_yield();
        }
    }
    return NULL;
}

TEST(single_threaded_capacity) {
    spsc_init(&s_q);
    for (uint32_t i = 0; i < SPSC_CAP; i++) {
        CHECK(spsc_push(&s_q, i));
    }
    CHECK(!spsc_push(&s_q, 999));
    uint32_t v;
    CHECK(spsc_pop(&s_q, &v) && v == 0);
    CHECK(spsc_push(&s_q, 999));
}

TEST(concurrent_in_order_no_loss) {
    spsc_init(&s_q);
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    uint32_t expect = 1;
    int bad = 0;
    uint64_t spins = 0;
    while (expect <= N && spins < 2000000000u) {
        uint32_t v;
        if (spsc_pop(&s_q, &v)) {
            bad += (v != expect);
            expect++;
        } else {
            spins++;
        }
    }
    pthread_join(t, NULL);
    CHECK_EQ(expect, N + 1u);
    CHECK_EQ(bad, 0);
}
