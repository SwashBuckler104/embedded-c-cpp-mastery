#include "api.h"

uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo) {
    uint32_t hi;
    uint32_t lo;
    uint32_t hi2;
    do {
        hi = read_hi();
        lo = read_lo();
        hi2 = read_hi();
    } while (hi != hi2); /* a carry happened in between: lo may belong to either hi */
    return ((uint64_t)hi << 32) | lo;
}
