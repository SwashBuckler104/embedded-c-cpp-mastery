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
 * C11 mutexes (mtx_t) and condition variables (cnd_t) must be set up with mtx_init and
 * cnd_init before use, and released with mtx_destroy and cnd_destroy.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g condvar_handoff.c -o condvar_handoff && ./condvar_handoff
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <threads.h>

typedef struct {
    mtx_t m;
    cnd_t cv;
    bool ready;     /* the predicate */
    uint32_t value; /* the data it guards */
} mailbox_t;

static mailbox_t s_box;

static int producer(void *arg) {
    (void)arg;
    mtx_lock(&s_box.m);
    s_box.value = 42;   /* write the data ... */
    s_box.ready = true; /* ... then the predicate, both under the lock */
    cnd_signal(&s_box.cv);
    mtx_unlock(&s_box.m);
    return 0;
}

int main(void) {
    mtx_init(&s_box.m, mtx_plain);
    cnd_init(&s_box.cv);

    printf("--- 1. The waiter sleeps until the predicate holds ---\n");
    thrd_t t;
    if (thrd_create(&t, producer, NULL) != thrd_success) {
        printf("thrd_create failed\n");
        return 1;
    }
    mtx_lock(&s_box.m);
    while (!s_box.ready) { /* while, never if: wakeups can be spurious */
        cnd_wait(&s_box.cv, &s_box.m); /* unlocks, sleeps, relocks on wake */
    }
    const uint32_t v = s_box.value;
    mtx_unlock(&s_box.m);
    thrd_join(t, NULL);
    printf("value = %u  (read under the same mutex the producer used)\n", v);

    printf("\n--- 2. No lost wakeup when the signal comes before the wait ---\n");
    s_box.ready = false; /* safe without the lock: no other thread is running */
    if (thrd_create(&t, producer, NULL) != thrd_success) {
        printf("thrd_create failed\n");
        return 1;
    }
    thrd_join(t, NULL); /* the producer has signalled already: nobody was waiting */
    mtx_lock(&s_box.m);
    unsigned sleeps = 0;
    while (!s_box.ready) {
        cnd_wait(&s_box.cv, &s_box.m);
        sleeps++;
    }
    mtx_unlock(&s_box.m);
    printf("slept %u times  (the loop saw ready == true and never waited; a bare\n", sleeps);
    printf("  wait() without the check would sleep forever on the lost signal)\n");

    cnd_destroy(&s_box.cv);
    mtx_destroy(&s_box.m);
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
