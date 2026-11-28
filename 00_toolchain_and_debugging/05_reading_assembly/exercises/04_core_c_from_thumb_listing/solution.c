#include "api.h"

/* Saturate to the int16_t range. */
int16_t mystery_c(int32_t x) {
    if (x > INT16_MAX) {
        return INT16_MAX;
    }
    if (x < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)x;
}

/* Unsigned division by 3, which the compiler implements as a multiply by
 * 0xAAAAAAAB (about 2^33 / 3) and a shift. */
uint32_t mystery_d(uint32_t x) { return x / 3u; }
