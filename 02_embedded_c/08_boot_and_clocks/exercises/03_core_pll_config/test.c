#include <stdint.h>

#include "api.h"
#include "emb_test.h"

#define MHZ 1000000u

static void check_cfg(uint32_t hse, uint32_t sys, bool usb, pll_cfg_t want) {
    pll_cfg_t c = {0, 0, 0, 0};
    REQUIRE(pll_find(hse, sys, usb, &c));
    CHECK_EQ(c.m, want.m);
    CHECK_EQ(c.n, want.n);
    CHECK_EQ(c.p, want.p);
    CHECK_EQ(c.q, want.q);
}

TEST(common_crystals_with_usb) {
    check_cfg(8 * MHZ, 168 * MHZ, true, (pll_cfg_t){4, 168, 2, 7});  /* 2 MHz VCO input */
    check_cfg(25 * MHZ, 168 * MHZ, true, (pll_cfg_t){25, 336, 2, 7}); /* only M = 25 divides */
    check_cfg(16 * MHZ, 84 * MHZ, true, (pll_cfg_t){8, 168, 4, 7});   /* P = 2 fails the USB rule */
    check_cfg(12 * MHZ, 120 * MHZ, true, (pll_cfg_t){6, 120, 2, 5});
    check_cfg(26 * MHZ, 168 * MHZ, true, (pll_cfg_t){13, 168, 2, 7});
    check_cfg(8 * MHZ, 48 * MHZ, true, (pll_cfg_t){4, 96, 4, 4});     /* VCO >= 100 MHz forces P = 4 */
}

TEST(without_usb_q_just_stays_legal) {
    check_cfg(8 * MHZ, 100 * MHZ, false, (pll_cfg_t){4, 100, 2, 5});  /* 200 MHz / 5 = 40 MHz */
    check_cfg(25 * MHZ, 100 * MHZ, false, (pll_cfg_t){13, 104, 2, 5}); /* VCO input 1.92 MHz */
    check_cfg(8 * MHZ, 16 * MHZ, false, (pll_cfg_t){4, 64, 8, 3});
}

TEST(impossible_requests) {
    pll_cfg_t c = {9, 9, 9, 9};
    CHECK(!pll_find(8 * MHZ, 180 * MHZ, false, &c)); /* above the 168 MHz limit */
    CHECK(!pll_find(8 * MHZ, 100 * MHZ, true, &c));  /* lcm(48, 100) MHz is out of VCO range */
    CHECK(!pll_find(200 * MHZ, 168 * MHZ, false, &c)); /* VCO input can't get below 2 MHz */
    CHECK(!pll_find(1 * MHZ, 168 * MHZ, false, &c));   /* ...or above 1 MHz */
    CHECK(!pll_find(0, 168 * MHZ, false, &c));
    CHECK(!pll_find(8 * MHZ, 0, false, &c));
    CHECK_EQ(c.m, 9); /* untouched on failure */
}

TEST(timer_clocks_double_behind_a_divided_bus) {
    CHECK_EQ(timer_clock_hz(168 * MHZ, 1), 168 * MHZ);
    CHECK_EQ(timer_clock_hz(168 * MHZ, 2), 168 * MHZ);
    CHECK_EQ(timer_clock_hz(168 * MHZ, 4), 84 * MHZ);
    CHECK_EQ(timer_clock_hz(16 * MHZ, 1), 16 * MHZ);
    CHECK_EQ(timer_clock_hz(100 * MHZ, 16), 12500000u);
}
