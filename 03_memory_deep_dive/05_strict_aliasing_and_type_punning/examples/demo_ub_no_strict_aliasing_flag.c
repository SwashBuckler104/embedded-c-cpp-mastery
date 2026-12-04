/*
 * demo_ub_no_strict_aliasing_flag.c - DELIBERATE undefined behaviour, made predictable by a flag
 *
 * The same aliasing violation as
 * 01_c_foundations/10_undefined_behaviour/examples/demo_ub_strict_aliasing.c,
 * compiled with -O2 -fno-strict-aliasing.
 *
 * With the flag, GCC and Clang stop assuming that differently typed pointers
 * don't alias, so store_and_read re-reads *i and returns 0 even at -O2. The
 * Linux kernel builds with this flag for exactly this reason. It is still
 * undefined by the C standard: the flag is a compiler-specific promise, and
 * it costs some optimisation everywhere. The portable fix is memcpy (see
 * aliasing_rules.c).
 *
 * EMB-EXTRA-FLAGS: -O2 -fno-strict-aliasing
 *
 * Build and run it with and without the flag, and compare:
 *   gcc -std=c17 -Wall -Wextra -g -O2 -fno-strict-aliasing demo_ub_no_strict_aliasing_flag.c -o demo && ./demo
 *   gcc -std=c17 -Wall -Wextra -g -O2 demo_ub_no_strict_aliasing_flag.c -o demo && ./demo
 *
 * No EMB-EXPECT marker: no sanitizer reports this, so the checker only builds it.
 */
#include <stdio.h>

__attribute__((noinline)) static int store_and_read(int *i, float *f) {
    *i = 1;
    /* if f aliases i, this overwrites it ... */
    *f = 0.0f;
    /* ... and with -fno-strict-aliasing the compiler re-reads it */
    return *i;
}

int main(void) {
    int x = 0;
    /* UB: a float lvalue on an int object */
    const int r = store_and_read(&x, (float *)(void *)&x);
    printf("store_and_read returned %d (x is now %d)\n", r, x);
    return 0;
}
