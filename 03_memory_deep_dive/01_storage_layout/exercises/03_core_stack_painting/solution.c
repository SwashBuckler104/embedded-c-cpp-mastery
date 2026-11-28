#include "api.h"

void stack_paint(uint32_t *lo, uint32_t *hi) {
    for (uint32_t *p = lo; p < hi; p++) {
        *p = STACK_PAINT;
    }
}

size_t stack_free_bytes(const uint32_t *lo, const uint32_t *hi) {
    const uint32_t *p = lo;
    while (p < hi && *p == STACK_PAINT) {
        p++;
    }
    return (size_t)(p - lo) * sizeof(uint32_t);
}

size_t stack_high_water_bytes(const uint32_t *lo, const uint32_t *hi) {
    return (size_t)(hi - lo) * sizeof(uint32_t) - stack_free_bytes(lo, hi);
}
