/*
 * demo_ub_shift_too_far.c - DELIBERATE undefined behaviour: shifting too far
 *
 * Shifting by a count >= the width of the (promoted) left operand.
 *
 * UBSan reports:
 *   runtime error: shift exponent 32 is too large for 32-bit type 'unsigned int'
 * On x86 the hardware masks the count to 5 bits, so 1u << 32 often yields 1.
 * On ARM, register shifts use the bottom byte, so 1u << 32 yields 0. Same C,
 * different answers: that is what UB looks like in practice.
 *
 * EMB-EXPECT(asan-ubsan): shift exponent 32 is too large
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_shift_too_far.c -o demo_ub_shift_too_far && ./demo_ub_shift_too_far
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    volatile unsigned n = 32;
    uint32_t mask = 1u << n; /* UB */
    printf("1u << 32 = %u\n", (unsigned)mask);
    return 0;
}
