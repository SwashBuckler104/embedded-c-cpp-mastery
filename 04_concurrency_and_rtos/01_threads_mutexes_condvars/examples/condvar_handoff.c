/*
 * condvar_handoff.c - one thread waits until another says "the data is ready"
 *
 * A condition variable lets a thread sleep until some condition on shared data becomes true.
 * The condition itself (the "predicate", here `ready`) lives in ordinary variables protected
 * by a mutex. The condition variable carries no data; it is only a place to sleep and wake.
 *
 *   waiter:     lock; while (!ready) wait(cv, m); use the data; unlock
 *   signaller:  lock; write the data; ready = true; signal(cv); unlock
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -pthread condvar_handoff.c -o condvar_handoff && ./condvar_handoff
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t cv;
    bool ready;     /* the predicate */
    uint32_t value; /* the data it guards */
} mailbox_t;

static mailbox_t s_box = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, false, 0};

static void *producer(void *arg) {
    (void)arg;
    pthread_mutex_lock(&s_box.m);
    s_box.value = 42;   /* write the data ... */
    s_box.ready = true; /* ... then the predicate, both under the lock */
    pthread_cond_signal(&s_box.cv);
    pthread_mutex_unlock(&s_box.m);
    return NULL;
}

int main(void) {
    printf("--- 1. The waiter sleeps until the predicate holds ---\n");
    pthread_t t;
    if (pthread_create(&t, NULL, producer, NULL) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    pthread_mutex_lock(&s_box.m);
    while (!s_box.ready) { /* while, never if: wakeups can be spurious */
        pthread_cond_wait(&s_box.cv, &s_box.m); /* unlocks, sleeps, relocks on wake */
    }
    const uint32_t v = s_box.value;
    pthread_mutex_unlock(&s_box.m);
    pthread_join(t, NULL);
    printf("value = %u  (read under the same mutex the producer used)\n", v);

    printf("\n--- 2. No lost wakeup when the signal comes before the wait ---\n");
    s_box.ready = false; /* safe without the lock: no other thread is running */
    if (pthread_create(&t, NULL, producer, NULL) != 0) {
        printf("pthread_create failed\n");
        return 1;
    }
    pthread_join(t, NULL); /* the producer has signalled already: nobody was waiting */
    pthread_mutex_lock(&s_box.m);
    unsigned sleeps = 0;
    while (!s_box.ready) {
        pthread_cond_wait(&s_box.cv, &s_box.m);
        sleeps++;
    }
    pthread_mutex_unlock(&s_box.m);
    printf("slept %u times  (the loop saw ready == true and never waited; a bare\n", sleeps);
    printf("  wait() without the check would sleep forever on the lost signal)\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The waiter sleeps until the predicate holds ---
 *   value = 42  (read under the same mutex the producer used)
 *
 *   --- 2. No lost wakeup when the signal comes before the wait ---
 *   slept 0 times  (the loop saw ready == true and never waited; a bare
 *     wait() without the check would sleep forever on the lost signal)
 */
