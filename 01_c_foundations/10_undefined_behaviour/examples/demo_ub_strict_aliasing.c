/*
 * demo_ub_strict_aliasing.c - DELIBERATE undefined behaviour: breaking strict aliasing
 *
 * Accessing an object through a pointer to an incompatible type.
 *
 * The compiler may assume an int* and a float* never point to the same
 * memory, so in `store_and_read` it can return the constant 1 without
 * re-reading *i after the float store. At -O2, GCC 11 and Clang 14 print 1.
 * At -O0 they print the bit pattern of 0.0f, which is 0. No sanitizer in GCC 11 or
 * Clang 14 detects this (Clang 20 added an experimental TypeSanitizer).
 * The fix is memcpy (see 03_memory_deep_dive/05_strict_aliasing).
 *
 * Build and run it twice, without and with optimisation, and compare:
 *   gcc -std=c17 -Wall -Wextra -g -O0 demo_ub_strict_aliasing.c -o demo_ub_strict_aliasing && ./demo_ub_strict_aliasing
 *   gcc -std=c17 -Wall -Wextra -g -O2 demo_ub_strict_aliasing.c -o demo_ub_strict_aliasing && ./demo_ub_strict_aliasing
 *
 * No EMB-EXPECT marker: no sanitizer reports this, so the checker only builds it.
 */
#include <stdio.h>

__attribute__((noinline)) static int store_and_read(int *i, float *f) {
    *i = 1;
    *f = 0.0f;   /* if f aliases i, this overwrote it ... */
    return *i;   /* ... but the optimiser may return 1 anyway */
}

int main(void) {
    int x = 0;
    int r = store_and_read(&x, (float *)(void *)&x); /* UB: float lvalue on an int object */
    printf("store_and_read returned %d (x is now %d)\n", r, x);
    return 0;
}
