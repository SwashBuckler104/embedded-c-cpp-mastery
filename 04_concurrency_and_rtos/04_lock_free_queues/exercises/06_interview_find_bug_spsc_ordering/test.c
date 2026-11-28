#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>

#include "api.h"
#include "emb_test.h"

static queue_t s_q;
enum { N = 300000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint64_t v = 1; v <= N; v++) {
        while (!q_push(&s_q, v * 0x9E3779B97F4A7C15ull)) {
            sched_yield();
        }
    }
    return NULL;
}

TEST(stream_is_intact) {
    q_init(&s_q);
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    int bad = 0;
    for (uint64_t expect = 1; expect <= N;) {
        uint64_t v;
        if (q_pop(&s_q, &v)) {
            bad += (v != expect * 0x9E3779B97F4A7C15ull);
            expect++;
        }
    }
    pthread_join(t, NULL);
    CHECK_EQ(bad, 0);
}
