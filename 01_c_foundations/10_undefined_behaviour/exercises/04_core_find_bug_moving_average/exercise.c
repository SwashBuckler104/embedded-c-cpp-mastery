/*
 * Exercise 04 - core (15 min) - Find the bug: the moving-average filter that eats its own index
 *
 * An 8-sample moving average smooths an ADC channel. After exactly eight samples the output
 * goes wrong, and on the target the filter occasionally "resets" itself. UBSan aborts with
 * index 8 out of bounds for type 'int16_t [8]'.
 *
 *     #define MAVG_WINDOW 8
 *     typedef struct {
 *         int16_t samples[MAVG_WINDOW];
 *         uint8_t next;      // index of the slot to overwrite next
 *         uint8_t count;     // samples seen, saturating at MAVG_WINDOW
 *         int32_t sum;       // running sum of the samples in the window
 *     } mavg_t;
 *
 *     void mavg_init(mavg_t *m);
 *     // Add x; return the mean (truncated toward zero) of the last min(count, WINDOW) samples.
 *     int16_t mavg_push(mavg_t *m, int16_t x);
 *
 * Fix exercise.c.
 *
 * WHY ASAN STAYS QUIET
 *   The overflowing write lands in m->next, the next field of the same struct. ASan only puts red
 *   zones between objects, not between struct members, so it can't see this. UBSan's bounds check
 *   knows the array type and catches it. Intra-object overflows like this one are why embedded
 *   code still gets memory corruption with ASan in CI.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

#define MAVG_WINDOW 8
typedef struct {
    int16_t samples[MAVG_WINDOW];
    uint8_t next;
    uint8_t count;
    int32_t sum;
} mavg_t;

/* ===================== YOUR CODE ===================== */

void mavg_init(mavg_t *m) {
    for (int i = 0; i < MAVG_WINDOW; i++) {
        m->samples[i] = 0;
    }
    m->next = 0;
    m->count = 0;
    m->sum = 0;
}

int16_t mavg_push(mavg_t *m, int16_t x) {
    if (m->count == MAVG_WINDOW) {
        m->sum -= m->samples[m->next]; /* drop the oldest sample */
    } else {
        m->count++;
    }
    m->samples[m->next] = x;
    m->sum += x;
    m->next++;
    if (m->next > MAVG_WINDOW) {
        m->next = 0;
    }
    return (int16_t)(m->sum / m->count);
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

static void test_warm_up_phase_uses_count(void) {
    mavg_t m;
    mavg_init(&m);
    check_eq((uintmax_t)mavg_push(&m, 10), 10, __LINE__);
    check_eq((uintmax_t)mavg_push(&m, 20), 15, __LINE__);
    check_eq((uintmax_t)mavg_push(&m, 30), 20, __LINE__);
}

static void test_long_run_matches_reference(void) {
    mavg_t m;
    mavg_init(&m);
    int16_t hist[64];
    for (int i = 0; i < 64; i++) {
        hist[i] = (int16_t)((i * 97) % 2001 - 1000);
        const int16_t got = mavg_push(&m, hist[i]);
        const int n = (i + 1 < MAVG_WINDOW) ? i + 1 : MAVG_WINDOW;
        int32_t s = 0;
        for (int k = i - n + 1; k <= i; k++) {
            s += hist[k];
        }
        check_eq((uintmax_t)got, (uintmax_t)((int16_t)(s / n)), __LINE__);
        check(m.next < MAVG_WINDOW, __LINE__);
        check(m.count <= MAVG_WINDOW, __LINE__);
    }
}

static void test_extremes_fit_in_running_sum(void) {
    mavg_t m;
    mavg_init(&m);
    for (int i = 0; i < 20; i++) {
        check_eq((uintmax_t)mavg_push(&m, INT16_MAX), (uintmax_t)INT16_MAX, __LINE__);
    }
    for (int i = 0; i < 8; i++) {
        (void)mavg_push(&m, INT16_MIN);
    }
    check_eq((uintmax_t)mavg_push(&m, INT16_MIN), (uintmax_t)INT16_MIN, __LINE__);
}

int main(void) {
    run("warm up phase uses count", test_warm_up_phase_uses_count);
    run("long run matches reference", test_long_run_matches_reference);
    run("extremes fit in running sum", test_extremes_fit_in_running_sum);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Trace next through eight pushes. Which value is it when the ninth push writes?
 *
 * 2. Compare > MAVG_WINDOW and >= MAVG_WINDOW.
 *
 * 3. Also check the running sum: when the window is full, the old sample in the slot must be
 *    subtracted before it's overwritten.
 */
