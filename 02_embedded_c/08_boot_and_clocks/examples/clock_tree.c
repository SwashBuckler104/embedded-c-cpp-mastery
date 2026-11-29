/*
 * A clock tree in numbers, modelled on an STM32F4 with an 8 MHz crystal.
 *
 *   HSE 8 MHz ─► /M ─► 2 MHz ─► xN ─► VCO 336 MHz ─┬─► /P ─► SYSCLK 168 MHz ─► AHB /1 ─► HCLK 168 MHz
 *                                                  └─► /Q ─► 48 MHz (USB, SDIO, RNG)    ├─► APB1 /4 ─► 42 MHz
 *                                                                                       └─► APB2 /2 ─► 84 MHz
 *
 * Each limit is a hardware rule: the VCO input and output ranges, a 168 MHz
 * core maximum, 42/84 MHz bus maximums, and an exact 48 MHz for USB. One more
 * rule catches people out: a timer on an APB bus whose prescaler isn't 1 runs
 * at twice that bus clock.
 */
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    uint32_t m, n, p, q;
} pll_t;

static uint32_t vco_hz(uint32_t hse, pll_t c) { return (uint32_t)((uint64_t)hse * c.n / c.m); }
static uint32_t sysclk_hz(uint32_t hse, pll_t c) { return vco_hz(hse, c) / c.p; }
static uint32_t usb_hz(uint32_t hse, pll_t c) { return vco_hz(hse, c) / c.q; }

static uint32_t timer_kernel_hz(uint32_t hclk, uint32_t apb_div) {
    uint32_t pclk = hclk / apb_div;
    return apb_div == 1u ? pclk : 2u * pclk;
}

TEST(the_168_mhz_configuration) {
    const uint32_t hse = 8000000u;
    const pll_t c = {.m = 4, .n = 168, .p = 2, .q = 7};
    CHECK_EQ(hse / c.m, 2000000u); /* VCO input: 1..2 MHz, 2 MHz gives the least jitter */
    CHECK_EQ(vco_hz(hse, c), 336000000u);
    CHECK_EQ(sysclk_hz(hse, c), 168000000u);
    CHECK_EQ(usb_hz(hse, c), 48000000u);
}

TEST(bus_and_timer_clocks) {
    const uint32_t hclk = 168000000u;
    CHECK_EQ(hclk / 4u, 42000000u);                    /* APB1 limit */
    CHECK_EQ(hclk / 2u, 84000000u);                    /* APB2 limit */
    CHECK_EQ(timer_kernel_hz(hclk, 4u), 84000000u);    /* TIM2..TIM7: twice APB1 */
    CHECK_EQ(timer_kernel_hz(hclk, 2u), 168000000u);   /* TIM1, TIM8: twice APB2 */
    CHECK_EQ(timer_kernel_hz(16000000u, 1u), 16000000u); /* prescaler 1: no doubling */
}
