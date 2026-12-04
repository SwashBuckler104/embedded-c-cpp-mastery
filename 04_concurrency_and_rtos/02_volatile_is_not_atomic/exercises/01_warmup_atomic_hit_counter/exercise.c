/*
 * Exercise 01 - warm-up (10 min) - An atomic event counter with read-and-clear
 *
 * An interrupt (or another thread) counts events, and a reporting task periodically reads the
 * count and resets it, without losing any event that arrives in between.
 *
 *     void     hits_record(void);          // called concurrently from many contexts
 *     uint32_t hits_take(void);            // returns the count since the last take, and resets it
 *
 * RULES
 *   - C11 <stdatomic.h>. No locks.
 *   - hits_take must be a single atomic step. A separate load and store would lose events that
 *     arrive between them.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

static volatile uint32_t s_hits; /* TODO: volatile is not atomic */

void hits_record(void) { s_hits++; }

uint32_t hits_take(void) {
    const uint32_t n = s_hits;
    s_hits = 0; /* TODO: events between these two lines are lost */
    return n;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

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

static void test_no_event_lost_while_taking(void) {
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
    check_eq((uintmax_t)total, (uintmax_t)((uint64_t)WRITERS * PER_WRITER), __LINE__);
    check_eq((uintmax_t)hits_take(), 0u, __LINE__);
}

int main(void) {
    run("no event lost while taking", test_no_event_lost_while_taking);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. atomic_fetch_add_explicit(&s_hits, 1, memory_order_relaxed) records an event.
 *
 * 2. atomic_exchange(&s_hits, 0) reads and resets in one indivisible operation.
 *
 * 3. Relaxed ordering suffices for a pure counter, because no other data is published with it.
 */
