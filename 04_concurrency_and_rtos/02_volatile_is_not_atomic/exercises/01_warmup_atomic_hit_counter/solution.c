/*
 * Solution 01 - An atomic event counter with read-and-clear
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

static atomic_uint_least32_t s_hits;

void hits_record(void) { atomic_fetch_add_explicit(&s_hits, 1u, memory_order_relaxed); }

uint32_t hits_take(void) {
    return (uint32_t)atomic_exchange_explicit(&s_hits, 0u, memory_order_relaxed);
}

/* ============ CHECKS (same as exercise.c) ============ */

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
