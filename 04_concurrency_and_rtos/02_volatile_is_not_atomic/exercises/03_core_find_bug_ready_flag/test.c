#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>

#include "api.h"
#include "emb_test.h"

enum { N = 20000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= N; i++) {
        const sample_t s = {(int32_t)i, 2 * (int32_t)i, -3 * (int32_t)i, i};
        mailbox_publish(&s);
    }
    return NULL;
}

TEST(every_sample_whole_and_in_order) {
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    uint32_t expect = 1;
    int torn = 0;
    int out_of_order = 0;
    while (expect <= N) {
        sample_t s;
        if (mailbox_take(&s)) {
            torn += (s.x != (int32_t)s.seq || s.y != 2 * (int32_t)s.seq || s.z != -3 * (int32_t)s.seq);
            out_of_order += (s.seq != expect);
            expect++;
        } else {
            sched_yield();
        }
    }
    pthread_join(t, NULL);
    CHECK_EQ(torn, 0);
    CHECK_EQ(out_of_order, 0);
}
