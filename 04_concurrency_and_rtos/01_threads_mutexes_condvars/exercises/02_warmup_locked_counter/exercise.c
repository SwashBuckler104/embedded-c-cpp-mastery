/*
 * Exercise 02 - warm-up (10 min) - A mutex-protected statistics counter
 *
 * Several threads record events into one shared counter. Every operation must be thread-safe,
 * and snapshot must return a consistent pair, where total and count come from the same moment.
 *
 *     typedef struct { pthread_mutex_t lock; uint64_t count; int64_t total; } stat_counter_t;
 *     int  stat_init(stat_counter_t *s);          // 0 on success
 *     void stat_add(stat_counter_t *s, int32_t value);
 *     void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total);
 *     void stat_destroy(stat_counter_t *s);
 *
 * RULES
 *   - Run it under --preset tsan. The checks hammers the counter from 4 threads.
 *   - Hold the lock for as little time as possible: only the field updates.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    pthread_mutex_t lock;
    uint64_t count;
    int64_t total;
} stat_counter_t;

/* ===================== YOUR CODE ===================== */

int stat_init(stat_counter_t *s) {
    s->count = 0;
    s->total = 0;
    return pthread_mutex_init(&s->lock, NULL);
}

void stat_add(stat_counter_t *s, int32_t value) {
    s->count++; /* TODO: unprotected read-modify-write */
    s->total += value;
}

void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total) {
    *count = s->count; /* TODO */
    *total = s->total;
}

void stat_destroy(stat_counter_t *s) { pthread_mutex_destroy(&s->lock); }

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

static stat_counter_t s_stats;
static int s_inconsistent; /* written by the reader thread, read after join */

static void *writer(void *arg) {
    (void)arg;
    for (int i = 0; i < 50000; i++) {
        stat_add(&s_stats, 2); /* total must always be 2 * count */
    }
    return NULL;
}

static void *reader(void *arg) {
    (void)arg;
    for (int i = 0; i < 20000; i++) {
        uint64_t c;
        int64_t t;
        stat_snapshot(&s_stats, &c, &t);
        if (t != 2 * (int64_t)c) {
            s_inconsistent = 1;
        }
    }
    return NULL;
}

static void test_concurrent_adds_are_exact_and_snapshots_consistent(void) {
    if (!check(stat_init(&s_stats) == 0, __LINE__)) return;
    pthread_t w[4];
    pthread_t r;
    for (int i = 0; i < 4; i++) {
        pthread_create(&w[i], NULL, writer, NULL);
    }
    pthread_create(&r, NULL, reader, NULL);
    for (int i = 0; i < 4; i++) {
        pthread_join(w[i], NULL);
    }
    pthread_join(r, NULL);
    uint64_t c;
    int64_t t;
    stat_snapshot(&s_stats, &c, &t);
    check_eq((uintmax_t)c, 200000u, __LINE__);
    check_eq((uintmax_t)t, 400000, __LINE__);
    check(!s_inconsistent, __LINE__);
    stat_destroy(&s_stats);
}

int main(void) {
    run("concurrent adds are exact and snapshots consistent",
        test_concurrent_adds_are_exact_and_snapshots_consistent);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. pthread_mutex_init(&s->lock, NULL), and pthread_mutex_destroy in stat_destroy.
 *
 * 2. Read both fields inside the same critical section in snapshot. Two separate lock/unlock pairs
 *    can return a count and total that never existed together.
 *
 * 3. Why not two atomics instead? (Each one would be consistent on its own, but the pair wouldn't
 *    be.)
 */
