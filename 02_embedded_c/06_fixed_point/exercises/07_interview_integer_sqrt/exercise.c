#include "api.h"

uint16_t isqrt32(uint32_t x) {
    /* TODO: way too slow and wrong for large x */
    uint32_t r = 0;
    while (r * r < x && r < 65535u) {
        r++;
    }
    return (uint16_t)r;
}

uint32_t isqrt64(uint64_t x) {
    /* TODO */
    (void)x;
    return 0;
}

uint32_t sqrt_q16(uint32_t x_q16) {
    /* TODO */
    (void)x_q16;
    return 0;
}
