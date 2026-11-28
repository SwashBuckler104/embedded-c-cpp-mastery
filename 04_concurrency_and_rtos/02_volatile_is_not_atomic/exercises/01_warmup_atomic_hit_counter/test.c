#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>

#include "api.h"
#include "emb_test.h"

enum { WRITERS = 4, PER_WRITER = 100000 };
static atomic_int s_done;

static void *writer(void *arg) {
    (void)arg;
    for (int i = 0; i < PER_WRITER; i++) {
        hits_record();
    }
    atomic_fetch_add(&s_done, 1);
    return NULL;
}

TEST(no_event_lost_while_taking) {
    pthread_t t[WRITERS];
    for (int i = 0; i < WRITERS; i++) {
        pthread_create(&t[i], NULL, writer, NULL);
    }
    uint64_t total = 0;
    while (atomic_load(&s_done) < WRITERS) {
        total += hits_take(); /* reporter runs concurrently with the writers */
    }
    for (int i = 0; i < WRITERS; i++) {
        pthread_join(t[i], NULL);
    }
    total += hits_take();
    CHECK_EQ(total, (uint64_t)WRITERS * PER_WRITER);
    CHECK_EQ(hits_take(), 0u);
}
