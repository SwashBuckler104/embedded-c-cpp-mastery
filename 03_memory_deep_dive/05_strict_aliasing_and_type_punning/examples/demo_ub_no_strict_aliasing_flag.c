/*
 * demo_ub_no_strict_aliasing_flag.c - the same aliasing violation as
 * 01_c_foundations/10_undefined_behaviour/examples/demo_ub_strict_aliasing.c,
 * compiled with -O2 -fno-strict-aliasing.
 *
 * With the flag, GCC and Clang stop assuming that differently typed pointers
 * don't alias, so store_and_read re-reads *i and returns 0. The Linux kernel
 * builds with this flag for exactly this reason. It is still undefined by the
 * C standard; the flag is a compiler-specific guarantee and costs some
 * optimisation everywhere. No sanitizer reports this (no EMB-EXPECT marker).
 *
 * EMB-COMPILE-OPTIONS: -O2 -fno-strict-aliasing
 */
#include <stdio.h>

#include "emb/compiler.h"

EMB_NOINLINE static int store_and_read(int *i, float *f) {
    *i = 1;
    *f = 0.0f;
    return *i;
}

int main(void) {
    int x = 0;
    const int r = store_and_read(&x, (float *)(void *)&x);
    printf("with -fno-strict-aliasing: store_and_read returned %d (x is %d)\n", r, x);
    return 0;
}
