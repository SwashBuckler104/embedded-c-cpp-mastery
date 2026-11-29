#ifndef PLL_CONFIG_API_H
#define PLL_CONFIG_API_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t m, n, p, q;
} pll_cfg_t;

bool pll_find(uint32_t hse_hz, uint32_t sysclk_hz, bool need_usb48, pll_cfg_t *out);
uint32_t timer_clock_hz(uint32_t hclk_hz, uint32_t apb_div);
#endif
