/*
 * condvar_handoff.c - the canonical condition-variable pattern:
 *
 *   waiter:  lock; while (!predicate) wait(cv, m); ...use state...; unlock
 *   signaller: lock; change state so the predicate holds; signal/broadcast; unlock
 *
 * The predicate lives in shared state protected by the mutex. The loop is
 * mandatory: wait() may return spuriously, and another waiter may have
 * consumed the state first. The condition variable itself carries no data.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t cv;
    bool ready;
    uint32_t value;
} mailbox_t;

static mailbox_t s_box = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, false, 0};

static void *producer(void *arg) {
    (void)arg;
    pthread_mutex_lock(&s_box.m);
    s_box.value = 42;   /* publish data ... */
    s_box.ready = true; /* ... and the predicate, under the lock */
    pthread_cond_signal(&s_box.cv);
    pthread_mutex_unlock(&s_box.m);
    return NULL;
}

TEST(wait_for_predicate) {
    pthread_t t;
    REQUIRE(pthread_create(&t, NULL, producer, NULL) == 0);
    pthread_mutex_lock(&s_box.m);
    while (!s_box.ready) { /* while, never if */
        pthread_cond_wait(&s_box.cv, &s_box.m); /* atomically unlocks, sleeps, relocks */
    }
    const uint32_t v = s_box.value;
    pthread_mutex_unlock(&s_box.m);
    pthread_join(t, NULL);
    CHECK_EQ(v, 42u);
}
