#include "api.h"

static int32_t sat32(int64_t x) {
    return x > INT32_MAX ? INT32_MAX : (x < INT32_MIN ? INT32_MIN : (int32_t)x);
}

int32_t q16_mul(int32_t a, int32_t b) {
    int64_t p = (int64_t)a * b; /* 32 fraction bits; |p| < 2^62 */
    /* Arithmetic right shift of a negative value: implementation-defined in C,
     * arithmetic on GCC and Clang. Adding half an LSB first rounds to nearest
     * with ties toward +infinity. */
    return sat32((p + 0x8000) >> 16);
}

int32_t q16_div(int32_t a, int32_t b) {
    if (b == 0) {
        return a > 0 ? INT32_MAX : (a < 0 ? INT32_MIN : 0);
    }
    int64_t n = (int64_t)a * 65536; /* keep 16 fraction bits in the quotient */
    int64_t d = b;
    int negative = (n < 0) != (d < 0);
    uint64_t un = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    uint64_t ud = d < 0 ? (uint64_t)0 - (uint64_t)d : (uint64_t)d;
    uint64_t q = (un + ud / 2u) / ud; /* round half away from zero, on magnitudes */
    if (negative) {
        return q > (uint64_t)INT32_MAX + 1u ? INT32_MIN : (int32_t)(0 - (int64_t)q);
    }
    return q > (uint64_t)INT32_MAX ? INT32_MAX : (int32_t)q;
}
