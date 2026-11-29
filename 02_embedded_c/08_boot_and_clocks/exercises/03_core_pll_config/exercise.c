#include "api.h"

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
