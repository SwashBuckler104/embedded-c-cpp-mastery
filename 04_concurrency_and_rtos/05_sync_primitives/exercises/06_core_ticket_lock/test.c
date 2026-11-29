#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <time.h>

#include "api.h"
#include "emb_test.h"

TEST(trylock_and_ticket_bookkeeping) {
    ticket_lock_t l;
    ticket_init(&l);
    CHECK(ticket_trylock(&l));
    CHECK(!ticket_trylock(&l)); /* held */
    CHECK_EQ(atomic_load(&l.next), 1u);
    ticket_unlock(&l);
    CHECK_EQ(atomic_load(&l.serving), 1u);
    ticket_lock(&l);
    CHECK_EQ(atomic_load(&l.next), 2u);
    ticket_unlock(&l);
    CHECK(ticket_trylock(&l));
    ticket_unlock(&l);
    CHECK_EQ(atomic_load(&l.next), atomic_load(&l.serving));
}

TEST(wraps_around_the_ticket_counter) {
    ticket_lock_t l;
    atomic_init(&l.next, 0xFFFFFFFEu);
    atomic_init(&l.serving, 0xFFFFFFFEu);
    for (int i = 0; i < 4; i++) {
        ticket_lock(&l);
        ticket_unlock(&l);
    }
    CHECK_EQ(atomic_load(&l.serving), 2u);
    CHECK(ticket_trylock(&l));
    ticket_unlock(&l);
}

/* ---- mutual exclusion: a plain counter under the lock ---- */
enum { THREADS = 4, ITERS = 20000 };
static ticket_lock_t s_l;
static long s_counter;

static void *incrementer(void *arg) {
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        ticket_lock(&s_l);
        s_counter++;
        ticket_unlock(&s_l);
    }
    return NULL;
}

TEST(mutual_exclusion) {
    ticket_init(&s_l);
    s_counter = 0;
    pthread_t t[THREADS];
    for (int i = 0; i < THREADS; i++) {
        pthread_create(&t[i], NULL, incrementer, NULL);
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(t[i], NULL);
    }
    CHECK_EQ(s_counter, (long)THREADS * ITERS);
}

/* ---- fairness: waiters get in in the order they arrived ---- */
static int s_order[2];
static int s_entered;

static void *waiter(void *arg) {
    ticket_lock(&s_l);
    if (s_entered < 2) {
        s_order[s_entered] = (int)(intptr_t)arg;
    }
    s_entered++;
    ticket_unlock(&s_l);
    return NULL;
}

static bool wait_for_next(unsigned value) {
    const struct timespec nap = {0, 1000000};
    for (int i = 0; i < 2000; i++) {
        if (atomic_load(&s_l.next) == value) {
            return true;
        }
        nanosleep(&nap, NULL);
    }
    return false;
}

TEST(fifo_order) {
    ticket_init(&s_l);
    s_entered = 0;
    ticket_lock(&s_l); /* main holds it: ticket 0 */
    pthread_t a, b;
    pthread_create(&a, NULL, waiter, (void *)(intptr_t)1);
    const bool a_queued = wait_for_next(2); /* A took ticket 1 */
    pthread_create(&b, NULL, waiter, (void *)(intptr_t)2);
    const bool b_queued = wait_for_next(3); /* B took ticket 2 */
    ticket_unlock(&s_l);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    CHECK(a_queued);
    CHECK(b_queued);
    CHECK_EQ(s_entered, 2);
    CHECK_EQ(s_order[0], 1);
    CHECK_EQ(s_order[1], 2);
}
