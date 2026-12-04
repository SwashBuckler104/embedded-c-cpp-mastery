/*
 * Exercise 01 - warm-up (10-15 min) - Track a minimum and maximum with compare-and-swap
 *
 * Several threads report loop-latency samples, and a monitor needs the worst (maximum) and best
 * (minimum) values seen. There's no atomic "max" instruction, so build one from
 * compare-and-swap.
 *
 *     typedef struct { _Atomic int32_t min, max; } extremes_t;
 *     void extremes_init(extremes_t *e);               // min = INT32_MAX, max = INT32_MIN
 *     void extremes_record(extremes_t *e, int32_t v);  // lock-free, any number of threads
 *
 * RULES
 *   - C11 atomic_compare_exchange_weak_explicit loops. No locks.
 *   - Don't write when the stored value is already better, which saves cache-line traffic.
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

typedef struct {
    _Atomic int32_t min;
    _Atomic int32_t max;
} extremes_t;

/* ===================== YOUR CODE ===================== */

void extremes_init(extremes_t *e) {
    atomic_init(&e->min, INT32_MAX);
    atomic_init(&e->max, INT32_MIN);
}

void extremes_record(extremes_t *e, int32_t v) {
    /* TODO: check-then-store is not atomic: another thread can store in between */
    if (v > atomic_load(&e->max)) {
        atomic_store(&e->max, v);
    }
    if (v < atomic_load(&e->min)) {
        atomic_store(&e->min, v);
    }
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

/*
 * HINTS (read one at a time)
 *
 * 1. Load cur. While v > cur, try to swap cur for v. On failure, CAS writes the fresh value into
 *    cur and the loop re-checks.
 *
 * 2. weak may fail spuriously (LL/SC on ARM), and the loop absorbs that. Use relaxed ordering: the
 *    value publishes no other data.
 *
 * 3. while (v > cur && !atomic_compare_exchange_weak_explicit(&e->max, &cur, v,
 *    memory_order_relaxed, memory_order_relaxed)) {}
 */
