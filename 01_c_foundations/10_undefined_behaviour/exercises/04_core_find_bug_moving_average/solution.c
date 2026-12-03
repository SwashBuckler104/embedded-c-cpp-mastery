/*
 * Solution 04 - Find the bug: the moving-average filter that eats its own index
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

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
        m->sum -= m->samples[m->next];
    } else {
        m->count++;
    }
    m->samples[m->next] = x;
    m->sum += x;
    m->next++;
    if (m->next >= MAVG_WINDOW) { /* valid indices are 0..WINDOW-1 */
        m->next = 0;
    }
    return (int16_t)(m->sum / m->count);
}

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
