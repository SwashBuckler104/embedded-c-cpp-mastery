/*
 * checked_arithmetic.c - handling overflow without undefined behaviour
 *
 * Signed overflow is undefined, so checking the result AFTER the add is too
 * late. Either test BEFORE the operation, use the GCC/Clang overflow
 * builtins (an add plus a check of the CPU's overflow flag), saturate in a
 * wider type, or use unsigned arithmetic, which wraps by definition.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g checked_arithmetic.c -o checked_arithmetic && ./checked_arithmetic
 */
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Pre-condition test: never performs an overflowing operation. */
static bool add_checked(int32_t a, int32_t b, int32_t *out) {
    if ((b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)) {
        return false;
    }
    *out = a + b;
    return true;
}

/* Saturating add, common in DSP/control code (clamp instead of wrap). */
static int16_t add_sat16(int16_t a, int16_t b) {
    const int32_t s = (int32_t)a + (int32_t)b; /* widen first: cannot overflow */
    if (s > INT16_MAX) {
        return INT16_MAX;
    }
    if (s < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)s;
}

static void show_checked(int32_t a, int32_t b) {
    int32_t r = 0;
    if (add_checked(a, b, &r)) {
        printf("add_checked(%d, %d): ok, %d\n", (int)a, (int)b, (int)r);
    } else {
        printf("add_checked(%d, %d): would overflow, refused\n", (int)a, (int)b);
    }
}

int main(void) {
    printf("--- 1. Check before the operation ---\n");
    show_checked(1, 2);
    show_checked(INT32_MAX, 1);
    show_checked(INT32_MIN, -1);
    show_checked(INT32_MIN, INT32_MAX);

    printf("\n--- 2. The compiler's overflow builtins ---\n");
    int32_t r = 0;
    bool overflow = __builtin_add_overflow(100, 200, &r);
    printf("__builtin_add_overflow(100, 200)       -> overflow %d, r = %d\n", overflow, (int)r);
    overflow = __builtin_add_overflow(INT32_MAX, 1, &r);
    printf("__builtin_add_overflow(INT32_MAX, 1)   -> overflow %d (reported, not UB)\n", overflow);
    overflow = __builtin_mul_overflow(65536, 65536, &r);
    printf("__builtin_mul_overflow(65536, 65536)   -> overflow %d\n", overflow);

    printf("\n--- 3. Saturate: clamp instead of wrapping ---\n");
    printf("add_sat16(30000, 10000)   = %d\n", add_sat16(30000, 10000));
    printf("add_sat16(-30000, -10000) = %d\n", add_sat16(-30000, -10000));
    printf("add_sat16(-5, 3)          = %d\n", add_sat16(-5, 3));

    printf("\n--- 4. Unsigned arithmetic wraps, by definition ---\n");
    /* Tick arithmetic relies on this: elapsed time survives the counter wrap. */
    const uint32_t start = 0xFFFFFFF0u;
    const uint32_t now = 0x00000010u; /* the counter wrapped in between */
    printf("now - start = 0x%X - 0x%X = %u ticks\n", (unsigned)now, (unsigned)start,
           (unsigned)(now - start));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Check before the operation ---
 *   add_checked(1, 2): ok, 3
 *   add_checked(2147483647, 1): would overflow, refused
 *   add_checked(-2147483648, -1): would overflow, refused
 *   add_checked(-2147483648, 2147483647): ok, -1
 *
 *   --- 2. The compiler's overflow builtins ---
 *   __builtin_add_overflow(100, 200)       -> overflow 0, r = 300
 *   __builtin_add_overflow(INT32_MAX, 1)   -> overflow 1 (reported, not UB)
 *   __builtin_mul_overflow(65536, 65536)   -> overflow 1
 *
 *   --- 3. Saturate: clamp instead of wrapping ---
 *   add_sat16(30000, 10000)   = 32767
 *   add_sat16(-30000, -10000) = -32768
 *   add_sat16(-5, 3)          = -2
 *
 *   --- 4. Unsigned arithmetic wraps, by definition ---
 *   now - start = 0x10 - 0xFFFFFFF0 = 32 ticks
 */
