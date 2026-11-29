#include "api.h"

#define MHZ 1000000ull

bool pll_find(uint32_t hse_hz, uint32_t sysclk_hz, bool need_usb48, pll_cfg_t *out) {
    static const uint32_t kP[] = {2, 4, 6, 8};
    if (hse_hz == 0u || sysclk_hz == 0u || sysclk_hz > 168u * MHZ) {
        return false;
    }
    for (uint32_t m = 2; m <= 63u; m++) {
        if ((uint64_t)hse_hz > 2u * MHZ * m || (uint64_t)hse_hz < 1u * MHZ * m) {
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
            if (n < 50u || n > 432u || vco < 100u * MHZ || vco > 432u * MHZ) {
                continue;
            }
            uint64_t q;
            if (need_usb48) {
                if (vco % (48u * MHZ) != 0u) {
                    continue;
                }
                q = vco / (48u * MHZ);
            } else {
                q = (vco + 48u * MHZ - 1u) / (48u * MHZ); /* smallest Q with vco / Q <= 48 MHz */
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
