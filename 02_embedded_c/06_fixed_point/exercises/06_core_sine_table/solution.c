#include "api.h"

/* First-quadrant sine for pos in 0..16384 (16384 = a quarter turn), with
 * linear interpolation between the 65 table entries. */
static int32_t quarter(uint32_t pos) {
    uint32_t i = pos >> 8;   /* 0..64 */
    uint32_t f = pos & 0xFFu; /* interpolation weight, /256 */
    int32_t a = kSinQuarter[i];
    int32_t b = i < 64u ? kSinQuarter[i + 1u] : a;
    return a + (((b - a) * (int32_t)f + 128) >> 8); /* arithmetic shift: GCC/Clang */
}

int16_t sin_q15(uint16_t angle) {
    uint32_t quadrant = (uint32_t)angle >> 14;
    uint32_t pos = angle & 0x3FFFu;
    int32_t v = (quadrant & 1u) ? quarter(16384u - pos) : quarter(pos);
    return (int16_t)(quadrant & 2u ? -v : v);
}

int16_t cos_q15(uint16_t angle) { return sin_q15((uint16_t)(angle + 16384u)); }
