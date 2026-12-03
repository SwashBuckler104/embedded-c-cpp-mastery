/*
 * clock_tree.c - an MCU clock tree in numbers (STM32F4 with an 8 MHz crystal)
 *
 *   HSE 8 MHz --/M=4--> 2 MHz --xN=168--> VCO 336 MHz
 *                                         |
 *                                         +--/Q=7--> 48 MHz (USB, SDIO, RNG)
 *                                         |
 *                                         +--/P=2--> SYSCLK 168 MHz --AHB /1--> HCLK 168 MHz
 *                                                                                  |
 *                                                                APB1 /4 <---------+---> APB2 /2
 *                                                                42 MHz                  84 MHz
 *
 * Each limit is a hardware rule: the VCO input and output ranges, a 168 MHz
 * core maximum, 42/84 MHz bus maximums, and an exact 48 MHz for USB. One more
 * rule catches people out: a timer on an APB bus whose prescaler isn't 1 runs
 * at twice that bus clock.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g clock_tree.c -o clock_tree && ./clock_tree
 */
#include <stdint.h>
#include <stdio.h>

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

int main(void) {
    printf("--- 1. The 168 MHz configuration ---\n");
    const uint32_t hse = 8000000u;
    const pll_t c = {.m = 4, .n = 168, .p = 2, .q = 7};
    printf("VCO input  = 8 MHz / M   = %9u Hz   (must be 1-2 MHz; 2 MHz gives the least jitter)\n",
           (unsigned)(hse / c.m));
    printf("VCO output = input * N   = %9u Hz\n", (unsigned)vco_hz(hse, c));
    printf("SYSCLK     = VCO / P     = %9u Hz   (the core maximum)\n", (unsigned)sysclk_hz(hse, c));
    printf("USB clock  = VCO / Q     = %9u Hz   (must be exactly 48 MHz)\n",
           (unsigned)usb_hz(hse, c));

    printf("\n--- 2. Bus and timer clocks ---\n");
    const uint32_t hclk = 168000000u;
    printf("APB1 = HCLK / 4 = %u Hz, APB2 = HCLK / 2 = %u Hz   (the bus limits)\n",
           (unsigned)(hclk / 4u), (unsigned)(hclk / 2u));
    /* A timer on a bus whose prescaler isn't 1 runs at twice the bus clock. */
    printf("timers on APB1 (TIM2-TIM7) run at %u Hz   (2 x APB1)\n",
           (unsigned)timer_kernel_hz(hclk, 4u));
    printf("timers on APB2 (TIM1, TIM8) run at %u Hz  (2 x APB2)\n",
           (unsigned)timer_kernel_hz(hclk, 2u));
    printf("with a prescaler of 1 there is no doubling: %u Hz\n",
           (unsigned)timer_kernel_hz(16000000u, 1u));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The 168 MHz configuration ---
 *   VCO input  = 8 MHz / M   =   2000000 Hz   (must be 1-2 MHz; 2 MHz gives the least jitter)
 *   VCO output = input * N   = 336000000 Hz
 *   SYSCLK     = VCO / P     = 168000000 Hz   (the core maximum)
 *   USB clock  = VCO / Q     =  48000000 Hz   (must be exactly 48 MHz)
 *
 *   --- 2. Bus and timer clocks ---
 *   APB1 = HCLK / 4 = 42000000 Hz, APB2 = HCLK / 2 = 84000000 Hz   (the bus limits)
 *   timers on APB1 (TIM2-TIM7) run at 84000000 Hz   (2 x APB1)
 *   timers on APB2 (TIM1, TIM8) run at 168000000 Hz  (2 x APB2)
 *   with a prescaler of 1 there is no doubling: 16000000 Hz
 */
