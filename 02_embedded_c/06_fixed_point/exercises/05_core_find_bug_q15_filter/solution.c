#include "api.h"

/* Bugs were: the product (30 fraction bits) was shifted by 16 instead of 15,
 * halving every result; and the difference x - y (range +-2.0) was squeezed
 * into int16_t, wrapping for large swings. Shift by 15 with rounding, keep the
 * difference in 32 bits, and saturate whenever narrowing back to Q15. */

static int16_t sat16(int32_t v) {
    return v > INT16_MAX ? INT16_MAX : (v < INT16_MIN ? INT16_MIN : (int16_t)v);
}

int16_t q15_mul(int16_t a, int16_t b) {
    int32_t p = (int32_t)a * b;
    return sat16((p + (1 << 14)) >> 15); /* -1 * -1 saturates to 0x7FFF */
}

int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha) {
    int32_t diff = (int32_t)x - *state;                      /* Q15, range +-2.0 */
    int32_t step = ((int32_t)alpha * diff + (1 << 14)) >> 15; /* still fits in 32 bits */
    *state = sat16((int32_t)*state + step);
    return *state;
}
