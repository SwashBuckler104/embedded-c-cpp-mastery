/*
 * demo_ub_strict_aliasing.c - DELIBERATE undefined behaviour: accessing an
 * object through an lvalue of an incompatible type.
 *
 * The compiler may assume an int* and a float* never point to the same
 * memory, so in `store_and_read` it can return the constant 1 without
 * re-reading *i after the float store. At -O2 GCC and Clang usually print 1.
 * At -O0 they print the bit pattern of 0.0f (0). No sanitizer in GCC 11 or
 * Clang 14 detects this (Clang 20 added an experimental TypeSanitizer).
 * The fix is memcpy (see 03_memory_deep_dive/05_strict_aliasing).
 *
 * EMB-COMPILE-OPTIONS: -O2
 */
#include <stdio.h>

#include "emb/compiler.h"

EMB_NOINLINE static int store_and_read(int *i, float *f) {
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
