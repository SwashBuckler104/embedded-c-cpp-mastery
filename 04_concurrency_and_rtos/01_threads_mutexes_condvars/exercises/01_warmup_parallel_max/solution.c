/*
 * Solution 01 - Parallel maximum with threads
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <threads.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

typedef struct {
    const int32_t *data;
    size_t begin, end;
    int32_t result;
    bool has_result;
} slice_t;

static int scan(void *arg) {
    slice_t *s = arg;
    for (size_t i = s->begin; i < s->end; i++) {
        if (!s->has_result || s->data[i] > s->result) {
            s->result = s->data[i];
            s->has_result = true;
        }
    }
    return 0;
}

int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads) {
    thrd_t tid[16];
    bool started[16];
    slice_t work[16];
    if (nthreads > 16u) {
        nthreads = 16u;
    }
    for (unsigned t = 0; t < nthreads; t++) {
        work[t] = (slice_t){data, t * n / nthreads, (t + 1u) * n / nthreads, 0, false};
        started[t] = thrd_create(&tid[t], scan, &work[t]) == thrd_success;
        if (!started[t]) {
            scan(&work[t]); /* no thread available: do the slice here */
        }
    }
    bool have = false;
    int32_t best = 0;
    for (unsigned t = 0; t < nthreads; t++) {
        if (started[t]) {
            thrd_join(tid[t], NULL);
        }
        if (work[t].has_result && (!have || work[t].result > best)) {
            best = work[t].result;
            have = true;
        }
    }
    return best;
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
