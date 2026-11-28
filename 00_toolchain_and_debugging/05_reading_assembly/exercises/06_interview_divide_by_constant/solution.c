#include "api.h"

/* x / 10 == (x * m) >> (32 + s) for m = ceil(2^(32+s) / 10). With s = 3:
 * m = ceil(2^35 / 10) = 0xCCCCCCCD, and the error term is small enough that
 * the result is exact for every 32-bit x. GCC and Clang emit exactly this. */
uint32_t div10_u32(uint32_t x) { return (uint32_t)(((uint64_t)x * 0xCCCCCCCDu) >> 35); }

uint32_t mod10_u32(uint32_t x) { return x - div10_u32(x) * 10u; }

/* x / 1000 == (x / 8) / 125, and x >> 3 is at most 8191. Then
 * m = ceil(2^20 / 125) = 8389 is exact for every 16-bit x (the test checks all
 * 65536), and 8191 * 8389 fits in 32 bits. A direct m = ceil(2^26 / 1000) is
 * also exact, but 65535 * 67109 overflows 32 bits. */
uint16_t div1000_u16(uint16_t x) { return (uint16_t)((((uint32_t)x >> 3) * 8389u) >> 20); }
