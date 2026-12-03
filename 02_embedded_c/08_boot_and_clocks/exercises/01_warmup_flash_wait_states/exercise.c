/*
 * Exercise 01 - warm-up (15 min) - Flash wait states, and the order of a clock change
 *
 * Flash is slower than a fast core. Above a certain clock the CPU must wait extra cycles on
 * every flash access, set in the flash latency register. How many depends on the clock and on
 * the supply voltage. This exercise's part (modelled on the STM32F4) allows at most 168 MHz and
 * needs:
 *
 *   Supply range  One more wait state for every  168 MHz needs
 *   VDD_2V7_3V6   30 MHz                         5 wait states
 *   VDD_2V4_2V7   24 MHz                         6 wait states
 *
 * So at 2.7-3.6 V: 0 wait states up to 30 MHz, 1 above 30 and up to 60 MHz, and so on.
 *
 * Changing the clock also has an order. Raise the wait states before speeding up (or the flash
 * is read too fast and the core fetches garbage), and lower them only after slowing down. Read
 * the latency register back after writing it, because the write takes effect a few cycles
 * later.
 *
 *     typedef enum { VDD_2V7_3V6, VDD_2V4_2V7 } vdd_range_t;
 *
 *     // Wait states needed for hclk_hz, or -1 if hclk_hz is 0 or above 168 MHz.
 *     int flash_wait_states(uint32_t hclk_hz, vdd_range_t range);
 *
 *     typedef enum { STEP_SET_LATENCY, STEP_VERIFY_LATENCY, STEP_SWITCH_CLOCK } step_kind_t;
 *     // value: wait states, or clock Hz
 *     typedef struct { step_kind_t kind; uint32_t value; } step_t;
 *
 *     // Write the steps to go from old_hz to new_hz into out[3]; return how many (0 on bad
 *     // input). If the wait states don't change, only STEP_SWITCH_CLOCK is needed. Otherwise the
 *     // plan is SET_LATENCY + VERIFY_LATENCY (both with the new wait states) and SWITCH_CLOCK,
 *     // in the safe order.
 *     size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

int flash_wait_states(uint32_t hclk_hz, vdd_range_t range) {
    /* TODO */
    (void)range;
    return (int)(hclk_hz / 30000000u);
}

size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]) {
    /* TODO */
    (void)old_hz;
    (void)range;
    out[0] = (step_t){STEP_SWITCH_CLOCK, new_hz};
    return 1;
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

/*
 * HINTS (read one at a time)
 *
 * 1. For a step of S Hz, the wait states are (hclk - 1) / S: 30 MHz gives 0, 30 000 001 Hz gives
 *    1.
 *
 * 2. Speeding up: latency first, then the clock. Slowing down: the clock first, then the latency.
 */
