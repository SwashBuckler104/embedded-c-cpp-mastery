/*
 * Solution 01 - Flash wait states, and the order of a clock change
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef enum { VDD_2V7_3V6, VDD_2V4_2V7 } vdd_range_t;
typedef enum { STEP_SET_LATENCY, STEP_VERIFY_LATENCY, STEP_SWITCH_CLOCK } step_kind_t;
typedef struct {
    step_kind_t kind;
    uint32_t value;
} step_t;

/* ===================== SOLUTION ===================== */

#define HCLK_MAX_HZ 168000000u

int flash_wait_states(uint32_t hclk_hz, vdd_range_t range) {
    if (hclk_hz == 0u || hclk_hz > HCLK_MAX_HZ) {
        return -1;
    }
    const uint32_t step = (range == VDD_2V7_3V6) ? 30000000u : 24000000u;
    return (int)((hclk_hz - 1u) / step);
}

size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]) {
    const int ws_old = flash_wait_states(old_hz, range);
    const int ws_new = flash_wait_states(new_hz, range);
    if (ws_old < 0 || ws_new < 0) {
        return 0;
    }
    const step_t set = {STEP_SET_LATENCY, (uint32_t)ws_new};
    const step_t verify = {STEP_VERIFY_LATENCY, (uint32_t)ws_new};
    const step_t clock = {STEP_SWITCH_CLOCK, new_hz};
    if (ws_new == ws_old) {
        out[0] = clock;
        return 1;
    }
    if (ws_new > ws_old) { /* speeding up: flash must be ready first */
        out[0] = set;
        out[1] = verify;
        out[2] = clock;
    } else { /* slowing down: keep the extra wait states until the clock is slow */
        out[0] = clock;
        out[1] = set;
        out[2] = verify;
    }
    return 3;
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

static void test_wait_states_at_3v3(void) {
    /* HSI after reset */
    check_eq((uintmax_t)flash_wait_states(16000000u, VDD_2V7_3V6), 0, __LINE__);
    check_eq((uintmax_t)flash_wait_states(30000000u, VDD_2V7_3V6), 0, __LINE__);
    check_eq((uintmax_t)flash_wait_states(30000001u, VDD_2V7_3V6), 1, __LINE__);
    check_eq((uintmax_t)flash_wait_states(84000000u, VDD_2V7_3V6), 2, __LINE__);
    check_eq((uintmax_t)flash_wait_states(120000000u, VDD_2V7_3V6), 3, __LINE__);
    check_eq((uintmax_t)flash_wait_states(168000000u, VDD_2V7_3V6), 5, __LINE__);
}

static void test_wait_states_at_low_voltage(void) {
    check_eq((uintmax_t)flash_wait_states(24000000u, VDD_2V4_2V7), 0, __LINE__);
    check_eq((uintmax_t)flash_wait_states(25000000u, VDD_2V4_2V7), 1, __LINE__);
    check_eq((uintmax_t)flash_wait_states(168000000u, VDD_2V4_2V7), 6, __LINE__);
}

static void test_out_of_range(void) {
    check_eq((uintmax_t)flash_wait_states(0u, VDD_2V7_3V6), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)flash_wait_states(168000001u, VDD_2V7_3V6), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)flash_wait_states(180000000u, VDD_2V4_2V7), (uintmax_t)(-1), __LINE__);
}

static void test_speeding_up_sets_latency_first(void) {
    step_t s[3] = {{0, 0}, {0, 0}, {0, 0}};
    if (!check_eq((uintmax_t)clock_change_plan(16000000u, 168000000u, VDD_2V7_3V6, s), 3,
                  __LINE__)) return;
    check_eq((uintmax_t)s[0].kind, (uintmax_t)STEP_SET_LATENCY, __LINE__);
    check_eq((uintmax_t)s[0].value, 5, __LINE__);
    check_eq((uintmax_t)s[1].kind, (uintmax_t)STEP_VERIFY_LATENCY, __LINE__);
    check_eq((uintmax_t)s[1].value, 5, __LINE__);
    check_eq((uintmax_t)s[2].kind, (uintmax_t)STEP_SWITCH_CLOCK, __LINE__);
    check_eq((uintmax_t)s[2].value, 168000000u, __LINE__);
}

static void test_slowing_down_switches_clock_first(void) {
    step_t s[3] = {{0, 0}, {0, 0}, {0, 0}};
    if (!check_eq((uintmax_t)clock_change_plan(168000000u, 16000000u, VDD_2V7_3V6, s), 3,
                  __LINE__)) return;
    check_eq((uintmax_t)s[0].kind, (uintmax_t)STEP_SWITCH_CLOCK, __LINE__);
    check_eq((uintmax_t)s[0].value, 16000000u, __LINE__);
    check_eq((uintmax_t)s[1].kind, (uintmax_t)STEP_SET_LATENCY, __LINE__);
    check_eq((uintmax_t)s[1].value, 0, __LINE__);
    check_eq((uintmax_t)s[2].kind, (uintmax_t)STEP_VERIFY_LATENCY, __LINE__);
}

static void test_same_wait_states_needs_only_the_switch(void) {
    step_t s[3] = {{0, 0}, {0, 0}, {0, 0}};
    if (!check_eq((uintmax_t)clock_change_plan(150000000u, 168000000u, VDD_2V4_2V7, s), 1,
                  __LINE__)) return;
    check_eq((uintmax_t)s[0].kind, (uintmax_t)STEP_SWITCH_CLOCK, __LINE__);
    check_eq((uintmax_t)s[0].value, 168000000u, __LINE__);
    check_eq((uintmax_t)clock_change_plan(16000000u, 200000000u, VDD_2V7_3V6, s), 0, __LINE__);
}

int main(void) {
    run("wait states at 3v3", test_wait_states_at_3v3);
    run("wait states at low voltage", test_wait_states_at_low_voltage);
    run("out of range", test_out_of_range);
    run("speeding up sets latency first", test_speeding_up_sets_latency_first);
    run("slowing down switches clock first", test_slowing_down_switches_clock_first);
    run("same wait states needs only the switch", test_same_wait_states_needs_only_the_switch);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
