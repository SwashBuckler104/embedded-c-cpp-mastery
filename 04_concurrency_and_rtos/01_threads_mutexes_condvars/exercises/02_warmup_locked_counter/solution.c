/*
 * Solution 02 - A mutex-protected statistics counter
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

int stat_init(stat_counter_t *s) {
    s->count = 0;
    s->total = 0;
    return pthread_mutex_init(&s->lock, NULL);
}

void stat_add(stat_counter_t *s, int32_t value) {
    pthread_mutex_lock(&s->lock);
    s->count++;
    s->total += value;
    pthread_mutex_unlock(&s->lock);
}

void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total) {
    pthread_mutex_lock(&s->lock); /* both fields from the same instant */
    *count = s->count;
    *total = s->total;
    pthread_mutex_unlock(&s->lock);
}

void stat_destroy(stat_counter_t *s) { pthread_mutex_destroy(&s->lock); }

/* ============ CHECKS (same as exercise.c) ============ */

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
