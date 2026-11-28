#include "api.h"

/* TODO: these are the textbook versions. Every one of them overflows. */

uint32_t avg_u32(uint32_t a, uint32_t b) { return (a + b) / 2u; }

size_t midpoint(size_t lo, size_t hi) { return (lo + hi) / 2u; }

int32_t avg_i32(int32_t a, int32_t b) {
    /* (a + b) / 2 would be UB on overflow; this stub avoids the UB by
     * wrapping in unsigned arithmetic, so the tests fail instead of crashing. */
    uint32_t sum = (uint32_t)a + (uint32_t)b;
    return (int32_t)sum / 2;
}
