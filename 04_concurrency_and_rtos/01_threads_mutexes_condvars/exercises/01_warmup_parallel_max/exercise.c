/*
 * Exercise 01 - warm-up (10-15 min) - Parallel maximum with pthreads
 *
 * Find the maximum of an array using nthreads POSIX threads. Each thread scans its own slice
 * and writes its result into its own slot. The main thread combines the slots after joining.
 *
 *     // n >= 1, 1 <= nthreads <= 16. Returns the maximum value.
 *     int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads);
 *
 * RULES
 *   - pthread_create/pthread_join. No shared variable written by more than one thread.
 *   - Slices must cover every element exactly once, including when n isn't divisible by nthreads,
 *     and when nthreads > n (some slices are then empty).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads) {
    (void)data;
    (void)n;
    (void)nthreads;
    return 0; /* TODO */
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

static void test_max_with_various_thread_counts(void) {
    enum { N = 10007 };
    static int32_t d[N];
    for (int32_t i = 0; i < N; i++) {
        d[i] = (i * 7919) % 20011 - 10000;
    }
    d[N - 1] = 123456; /* max in the last slice's last element */
    for (unsigned t = 1; t <= 16; t++) {
        check_eq((uintmax_t)parallel_max(d, N, t), 123456, __LINE__);
    }
}

static void test_more_threads_than_elements_and_negatives(void) {
    const int32_t d[3] = {-9, -2, -7};
    check_eq((uintmax_t)parallel_max(d, 3, 8), (uintmax_t)(-2), __LINE__);
    const int32_t one[1] = {INT32_MIN};
    check_eq((uintmax_t)parallel_max(one, 1, 4), (uintmax_t)INT32_MIN, __LINE__);
}

int main(void) {
    run("max with various thread counts", test_max_with_various_thread_counts);
    run("more threads than elements and negatives", test_more_threads_than_elements_and_negatives);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Slice t is [t * n / T, (t + 1) * n / T). That formula distributes the remainder and handles
 *    empty slices.
 *
 * 2. Pass each thread a pointer to its own struct {data, begin, end, result, has_result}.
 *
 * 3. pthread_join is a synchronisation point. After it returns, the thread's writes to its struct
 *    are visible without a lock.
 */
