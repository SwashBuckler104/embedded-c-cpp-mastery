/*
 * Exercise 03 - core (30 min) - Find a PLL configuration for a target clock
 *
 * A PLL turns a crystal (HSE) into a fast system clock: VCO = HSE / M * N, SYSCLK = VCO / P,
 * and a second output VCO / Q feeds USB, which needs exactly 48 MHz. This exercise's part
 * (modelled on the STM32F4) has these rules:
 *
 *   Quantity  Allowed
 *   M         2..63, and the VCO input HSE / M must be within 1..2 MHz
 *   N         50..432, and the VCO output must be within 100..432 MHz
 *   P         2, 4, 6 or 8; SYSCLK at most 168 MHz
 *   Q         2..15; VCO / Q at most 48 MHz, and exactly 48 MHz when USB is used
 *
 *     typedef struct { uint32_t m, n, p, q; } pll_cfg_t;
 *
 *     // Find a configuration giving exactly sysclk_hz. Search M upward from the smallest valid
 *     // value (the highest VCO input, which gives the least jitter), and for each M try P = 2,
 *     // 4, 6, 8 in order; take the first combination that satisfies every rule. Q is then 48 MHz
 *     // exactly if need_usb48, otherwise the smallest Q that keeps VCO / Q <= 48 MHz. Returns
 *     // false (out untouched) if no combination works.
 *     bool pll_find(uint32_t hse_hz, uint32_t sysclk_hz, bool need_usb48, pll_cfg_t *out);
 *
 *     // Timer kernel clock for a timer on an APB bus divided by apb_div (1, 2, 4, 8 or 16) from
 *     // hclk: the bus clock if apb_div is 1, otherwise twice the bus clock.
 *     uint32_t timer_clock_hz(uint32_t hclk_hz, uint32_t apb_div);
 *
 * Expected complexity: at most 62 x 4 candidates.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t m, n, p, q;
} pll_cfg_t;

/* ===================== YOUR CODE ===================== */

bool pll_find(uint32_t hse_hz, uint32_t sysclk_hz, bool need_usb48, pll_cfg_t *out) {
    /* TODO */
    (void)hse_hz;
    (void)sysclk_hz;
    (void)need_usb48;
    (void)out;
    return false;
}

uint32_t timer_clock_hz(uint32_t hclk_hz, uint32_t apb_div) {
    /* TODO */
    return hclk_hz / apb_div;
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

#define MHZ 1000000u

static void check_cfg(uint32_t hse, uint32_t sys, bool usb, pll_cfg_t want) {
    pll_cfg_t c = {0, 0, 0, 0};
    if (!check(pll_find(hse, sys, usb, &c), __LINE__)) return;
    check_eq((uintmax_t)c.m, (uintmax_t)want.m, __LINE__);
    check_eq((uintmax_t)c.n, (uintmax_t)want.n, __LINE__);
    check_eq((uintmax_t)c.p, (uintmax_t)want.p, __LINE__);
    check_eq((uintmax_t)c.q, (uintmax_t)want.q, __LINE__);
}

static void test_common_crystals_with_usb(void) {
    check_cfg(8 * MHZ, 168 * MHZ, true, (pll_cfg_t){4, 168, 2, 7});  /* 2 MHz VCO input */
    check_cfg(25 * MHZ, 168 * MHZ, true, (pll_cfg_t){25, 336, 2, 7}); /* only M = 25 divides */
    check_cfg(16 * MHZ, 84 * MHZ, true, (pll_cfg_t){8, 168, 4, 7});   /* P = 2 fails the USB rule */
    check_cfg(12 * MHZ, 120 * MHZ, true, (pll_cfg_t){6, 120, 2, 5});
    check_cfg(26 * MHZ, 168 * MHZ, true, (pll_cfg_t){13, 168, 2, 7});
    /* VCO >= 100 MHz forces P = 4 */
    check_cfg(8 * MHZ, 48 * MHZ, true, (pll_cfg_t){4, 96, 4, 4});
}

static void test_without_usb_q_just_stays_legal(void) {
    check_cfg(8 * MHZ, 100 * MHZ, false, (pll_cfg_t){4, 100, 2, 5});  /* 200 MHz / 5 = 40 MHz */
    check_cfg(25 * MHZ, 100 * MHZ, false, (pll_cfg_t){13, 104, 2, 5}); /* VCO input 1.92 MHz */
    check_cfg(8 * MHZ, 16 * MHZ, false, (pll_cfg_t){4, 64, 8, 3});
}

static void test_impossible_requests(void) {
    pll_cfg_t c = {9, 9, 9, 9};
    check(!pll_find(8 * MHZ, 180 * MHZ, false, &c), __LINE__); /* above the 168 MHz limit */
    /* lcm(48, 100) MHz is out of VCO range */
    check(!pll_find(8 * MHZ, 100 * MHZ, true, &c), __LINE__);
    /* VCO input can't get below 2 MHz */
    check(!pll_find(200 * MHZ, 168 * MHZ, false, &c), __LINE__);
    check(!pll_find(1 * MHZ, 168 * MHZ, false, &c), __LINE__);   /* ...or above 1 MHz */
    check(!pll_find(0, 168 * MHZ, false, &c), __LINE__);
    check(!pll_find(8 * MHZ, 0, false, &c), __LINE__);
    check_eq((uintmax_t)c.m, 9, __LINE__); /* untouched on failure */
}

static void test_timer_clocks_double_behind_a_divided_bus(void) {
    check_eq((uintmax_t)timer_clock_hz(168 * MHZ, 1), (uintmax_t)(168 * MHZ), __LINE__);
    check_eq((uintmax_t)timer_clock_hz(168 * MHZ, 2), (uintmax_t)(168 * MHZ), __LINE__);
    check_eq((uintmax_t)timer_clock_hz(168 * MHZ, 4), (uintmax_t)(84 * MHZ), __LINE__);
    check_eq((uintmax_t)timer_clock_hz(16 * MHZ, 1), (uintmax_t)(16 * MHZ), __LINE__);
    check_eq((uintmax_t)timer_clock_hz(100 * MHZ, 16), 12500000u, __LINE__);
}

int main(void) {
    run("common crystals with usb", test_common_crystals_with_usb);
    run("without usb q just stays legal", test_without_usb_q_just_stays_legal);
    run("impossible requests", test_impossible_requests);
    run("timer clocks double behind a divided bus", test_timer_clocks_double_behind_a_divided_bus);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. N = SYSCLK * P * M / HSE must be an integer: check (uint64_t)sysclk * p * m % hse == 0. Use
 *    64-bit arithmetic, since 168 MHz * 8 * 63 doesn't fit in 32 bits.
 *
 * 2. The VCO input range sets the M range: M >= ceil(HSE / 2 MHz) and HSE / M >= 1 MHz. Compare in
 *    integers: hse <= 2000000 * m and hse >= 1000000 * m.
 *
 * 3. With USB, the VCO must be a multiple of 48 MHz. 100 MHz with USB from any crystal is
 *    impossible: the VCO would need to be a multiple of both 48 and 100 MHz (lcm 1200 MHz), above
 *    the VCO limit.
 */
