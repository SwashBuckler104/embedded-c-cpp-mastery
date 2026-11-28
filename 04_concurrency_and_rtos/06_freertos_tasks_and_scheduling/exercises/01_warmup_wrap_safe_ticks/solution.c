#include "api.h"

bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout) {
    return (uint32_t)(now - start) >= timeout; /* modular difference: wrap-safe */
}

bool tick_after(uint32_t a, uint32_t b) {
    /* a - b in [1, 2^31 - 1] means a is later; portable, no signed conversion */
    return (uint32_t)(a - b) - 1u < 0x7FFFFFFFu;
}

uint32_t ticks_until(uint32_t now, uint32_t deadline) {
    return tick_after(deadline, now) ? (uint32_t)(deadline - now) : 0u;
}
