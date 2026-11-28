#include "api.h"

uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo) {
    const uint32_t hi = read_hi(); /* TODO: LO may wrap between these reads */
    const uint32_t lo = read_lo();
    return ((uint64_t)hi << 32) | lo;
}
