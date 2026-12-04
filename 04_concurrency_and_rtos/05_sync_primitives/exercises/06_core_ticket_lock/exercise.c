/*
 * Exercise 06 - core (25 min) - A fair spinlock: the ticket lock
 *
 * A test-and-set spinlock (03/02) is unfair: whichever core happens to win the race gets the
 * lock, and one core can be starved. A ticket lock works like a bakery queue: take a number,
 * wait until it's called. Many multicore kernels have used it for exactly this reason.
 *
 *       next:    5   ── fetch_add ──► you get ticket 5, next becomes 6
 *       serving: 3   ── you spin until serving == 5;  unlock: serving++
 *
 *     typedef struct { atomic_uint next, serving; } ticket_lock_t;
 *     void ticket_lock(ticket_lock_t *l);
 *     bool ticket_trylock(ticket_lock_t *l);   // only if free (next == serving); never spins
 *     void ticket_unlock(ticket_lock_t *l);
 *
 * Implement them in exercise.c, with the weakest memory orders that are correct.
 *
 * Follow-ups:
 *
 * 1. Why can't ticket_trylock just do fetch_add and give the ticket back if it's not served?
 * 2. What happens to a ticket lock if the thread holding the next ticket is preempted (or the
 *    core is taken by a higher-priority task)?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

/* A fair (FIFO) spinlock: take a ticket, wait until it's being served. */
typedef struct {
    atomic_uint next;    /* next ticket to hand out */
    atomic_uint serving; /* ticket currently allowed in */
} ticket_lock_t;

/* ===================== YOUR CODE ===================== */

void ticket_init(ticket_lock_t *l) {
    atomic_init(&l->next, 0u);
    atomic_init(&l->serving, 0u);
}

void ticket_lock(ticket_lock_t *l) {
    /* TODO */
    (void)l;
}

bool ticket_trylock(ticket_lock_t *l) {
    /* TODO */
    (void)l;
    return false;
}

void ticket_unlock(ticket_lock_t *l) {
    /* TODO */
    (void)l;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_trylock_and_ticket_bookkeeping(void) {
    ticket_lock_t l;
    ticket_init(&l);
    check(ticket_trylock(&l), __LINE__);
    check(!ticket_trylock(&l), __LINE__); /* held */
    check_eq((uintmax_t)atomic_load(&l.next), 1u, __LINE__);
    ticket_unlock(&l);
    check_eq((uintmax_t)atomic_load(&l.serving), 1u, __LINE__);
    ticket_lock(&l);
    check_eq((uintmax_t)atomic_load(&l.next), 2u, __LINE__);
    ticket_unlock(&l);
    check(ticket_trylock(&l), __LINE__);
    ticket_unlock(&l);
    check_eq((uintmax_t)atomic_load(&l.next), (uintmax_t)atomic_load(&l.serving), __LINE__);
}

static void test_wraps_around_the_ticket_counter(void) {
    ticket_lock_t l;
    atomic_init(&l.next, 0xFFFFFFFEu);
    atomic_init(&l.serving, 0xFFFFFFFEu);
    for (int i = 0; i < 4; i++) {
        ticket_lock(&l);
        ticket_unlock(&l);
    }
    check_eq((uintmax_t)atomic_load(&l.serving), 2u, __LINE__);
    check(ticket_trylock(&l), __LINE__);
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

static void test_mutual_exclusion(void) {
    ticket_init(&s_l);
    s_counter = 0;
    pthread_t t[THREADS];
    for (int i = 0; i < THREADS; i++) {
        pthread_create(&t[i], NULL, incrementer, NULL);
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(t[i], NULL);
    }
    check_eq((uintmax_t)s_counter, (uintmax_t)((long)THREADS * ITERS), __LINE__);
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

static void test_fifo_order(void) {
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
    check(a_queued, __LINE__);
    check(b_queued, __LINE__);
    check_eq((uintmax_t)s_entered, 2, __LINE__);
    check_eq((uintmax_t)s_order[0], 1, __LINE__);
    check_eq((uintmax_t)s_order[1], 2, __LINE__);
}

int main(void) {
    run("trylock and ticket bookkeeping", test_trylock_and_ticket_bookkeeping);
    run("wraps around the ticket counter", test_wraps_around_the_ticket_counter);
    run("mutual exclusion", test_mutual_exclusion);
    run("fifo order", test_fifo_order);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. ticket_lock: my = fetch_add(&next, 1), then spin with acquire loads until serving == my.
 *    ticket_unlock: serving + 1 with a release store.
 *
 * 2. ticket_trylock: read serving, then compare_exchange(&next, serving, serving + 1). It succeeds
 *    only if nobody holds or waits for the lock.
 *
 * 3. 1. A ticket can't be returned: others may already have taken later tickets, and the lock
 *       would wait forever for a ticket nobody will release.
 *    2. Everyone behind it waits, even if the lock is free: FIFO fairness makes the lock as slow
 *       as its slowest waiter. That's one more reason to use spinlocks only for short sections,
 *       with preemption or interrupts disabled while holding them, as kernels do.
 */
