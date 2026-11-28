#include "api.h"

bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm) {
    if (baud == 0u) {
        return false;
    }
    uint64_t actual;
    uint32_t reg;
    if (!over8) {
        uint64_t div16 = ((uint64_t)f_clk + baud / 2u) / baud; /* 16 * USARTDIV */
        if (div16 < 16u || div16 > 0xFFFFu) {
            return false;
        }
        reg = (uint32_t)div16;
        actual = f_clk / div16;
    } else {
        uint64_t d = (2ull * f_clk + baud / 2u) / baud; /* 8 * USARTDIV */
        if (d < 16u || d > 0xFFFFu) {
            return false;
        }
        reg = (uint32_t)((d & ~0xFull) | ((d & 0x7u) >> 1));
        actual = 2ull * f_clk / d;
    }
    int64_t err = ((int64_t)actual - (int64_t)baud) * 1000000 / (int64_t)baud;
    if (err > 25000 || err < -25000) {
        return false;
    }
    *brr = reg;
    *error_ppm = (int32_t)err;
    return true;
}
