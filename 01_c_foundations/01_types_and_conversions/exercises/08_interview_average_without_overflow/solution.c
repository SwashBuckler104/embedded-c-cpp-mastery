#include "api.h"

uint32_t avg_u32(uint32_t a, uint32_t b) {
    /* a + b == 2 * (a & b) + (a ^ b): shared bits count twice, differing bits once. */
    return (a & b) + ((a ^ b) >> 1);
}

size_t midpoint(size_t lo, size_t hi) {
    return lo + (hi - lo) / 2u; /* hi - lo can't wrap because lo <= hi */
}

int32_t avg_i32(int32_t a, int32_t b) {
    if ((a < 0) != (b < 0)) {
        return (a + b) / 2; /* opposite signs: the sum is between a and b, no overflow */
    }
    /* Same sign: halve first, then add back the two lost halves. a % 2 and
     * b % 2 have the sign of their operand, so the correction is 0 or +-1. */
    return a / 2 + b / 2 + (a % 2 + b % 2) / 2;
}
