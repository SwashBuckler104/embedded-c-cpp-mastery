/*
 * demo_ub_signed_overflow.c - DELIBERATE undefined behaviour: signed integer overflow
 *
 * Signed integer overflow is UB in C and C++. Unsigned arithmetic wraps
 * (modulo 2^N) and is well defined.
 *
 * Under -fsanitize=undefined this prints, for the marked line:
 *   runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'
 * Without a sanitizer it usually "wraps" to INT_MIN, but the optimiser is
 * allowed to assume it never happens (see lesson section 3.2).
 *
 * EMB-EXPECT(asan-ubsan): runtime error: signed integer overflow
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_signed_overflow.c -o demo_ub_signed_overflow && ./demo_ub_signed_overflow
 */
#include <limits.h>
#include <stdio.h>

int main(void) {
    volatile int big = INT_MAX; /* volatile: stop the compiler folding it */
    unsigned int u = UINT_MAX;
    u = u + 1u; /* well defined: wraps to 0 */
    printf("unsigned wrap: %u\n", u);
    int r = big + 1; /* UB */
    printf("signed overflow produced %d\n", r);
    return 0;
}
