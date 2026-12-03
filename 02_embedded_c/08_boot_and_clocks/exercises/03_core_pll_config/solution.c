/*
 * Solution 03 - Find a PLL configuration for a target clock
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t m, n, p, q;
} pll_cfg_t;

/* ===================== SOLUTION ===================== */

#define ONE_MHZ 1000000ull /* 64-bit, so products like 432 MHz * n can't overflow */

bool pll_find(uint32_t hse_hz, uint32_t sysclk_hz, bool need_usb48, pll_cfg_t *out) {
    static const uint32_t kP[] = {2, 4, 6, 8};
    if (hse_hz == 0u || sysclk_hz == 0u || sysclk_hz > 168u * ONE_MHZ) {
        return false;
    }
    for (uint32_t m = 2; m <= 63u; m++) {
        if ((uint64_t)hse_hz > 2u * ONE_MHZ * m || (uint64_t)hse_hz < 1u * ONE_MHZ * m) {
            continue; /* VCO input outside 1..2 MHz */
        }
        for (unsigned i = 0; i < sizeof kP / sizeof kP[0]; i++) {
            const uint32_t p = kP[i];
            const uint64_t vco = (uint64_t)sysclk_hz * p;
            const uint64_t n_scaled = vco * m; /* N * HSE */
            if (n_scaled % hse_hz != 0u) {
                continue;
            }
            const uint64_t n = n_scaled / hse_hz;
            if (n < 50u || n > 432u || vco < 100u * ONE_MHZ || vco > 432u * ONE_MHZ) {
                continue;
            }
            uint64_t q;
            if (need_usb48) {
                if (vco % (48u * ONE_MHZ) != 0u) {
                    continue;
                }
                q = vco / (48u * ONE_MHZ);
            } else {
                /* the smallest Q with vco / Q <= 48 MHz */
                q = (vco + 48u * ONE_MHZ - 1u) / (48u * ONE_MHZ);
                if (q < 2u) {
                    q = 2u;
                }
            }
            if (q < 2u || q > 15u) {
                continue;
            }
            *out = (pll_cfg_t){m, (uint32_t)n, p, (uint32_t)q};
            return true;
        }
    }
    return false;
}

uint32_t timer_clock_hz(uint32_t hclk_hz, uint32_t apb_div) {
    const uint32_t pclk = hclk_hz / apb_div;
    return apb_div == 1u ? pclk : 2u * pclk;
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
