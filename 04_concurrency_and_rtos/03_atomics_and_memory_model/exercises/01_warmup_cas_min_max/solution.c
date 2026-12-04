/*
 * Solution 01 - Track a minimum and maximum with compare-and-swap
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    _Atomic int32_t min;
    _Atomic int32_t max;
} extremes_t;

/* ===================== SOLUTION ===================== */

void extremes_init(extremes_t *e) {
    atomic_init(&e->min, INT32_MAX);
    atomic_init(&e->max, INT32_MIN);
}

void extremes_record(extremes_t *e, int32_t v) {
    int32_t cur = atomic_load_explicit(&e->max, memory_order_relaxed);
    while (v > cur && !atomic_compare_exchange_weak_explicit(&e->max, &cur, v,
                                                             memory_order_relaxed,
                                                             memory_order_relaxed)) {
        /* cur now holds the latest value; the condition re-checks it */
    }
    cur = atomic_load_explicit(&e->min, memory_order_relaxed);
    while (v < cur && !atomic_compare_exchange_weak_explicit(&e->min, &cur, v,
                                                             memory_order_relaxed,
                                                             memory_order_relaxed)) {
    }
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

/* The true extremes are recorded exactly ONCE per round, in the middle of a
 * storm of ordinary values from other threads. A non-atomic
 * check-then-store can overwrite them with a smaller value, and since
 * nothing larger arrives later, the loss is permanent and visible. */
enum { HAMMERS = 3, PER_THREAD = 4000, ROUNDS = 200 };
static extremes_t s_e;
static atomic_int s_go;

static void *hammer(void *arg) {
    (void)arg;
    while (!atomic_load(&s_go)) {
    }
    for (int32_t i = 0; i < PER_THREAD; i++) {
        extremes_record(&s_e, i % 1000);
        extremes_record(&s_e, -(i % 1000));
    }
    return NULL;
}

static void test_rare_extremes_are_never_lost(void) {
    int lost = 0;
    for (int round = 0; round < ROUNDS && lost == 0; round++) {
        extremes_init(&s_e);
        atomic_store(&s_go, 0);
        pthread_t t[HAMMERS];
        for (int i = 0; i < HAMMERS; i++) {
            pthread_create(&t[i], NULL, hammer, NULL);
        }
        atomic_store(&s_go, 1);
        extremes_record(&s_e, 1000000);  /* the one true maximum */
        extremes_record(&s_e, -1000000); /* the one true minimum */
        for (int i = 0; i < HAMMERS; i++) {
            pthread_join(t[i], NULL);
        }
        lost += (atomic_load(&s_e.max) != 1000000) + (atomic_load(&s_e.min) != -1000000);
    }
    check_eq((uintmax_t)lost, 0, __LINE__);
}

static void test_single_values(void) {
    extremes_init(&s_e);
    extremes_record(&s_e, 7);
    check_eq((uintmax_t)atomic_load(&s_e.max), 7, __LINE__);
    check_eq((uintmax_t)atomic_load(&s_e.min), 7, __LINE__);
}

int main(void) {
    run("rare extremes are never lost", test_rare_extremes_are_never_lost);
    run("single values", test_single_values);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
