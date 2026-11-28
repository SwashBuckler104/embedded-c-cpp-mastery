/*
 * demo_ub_unsequenced.c - DELIBERATE undefined behaviour: modifying a variable
 * twice (or modifying and reading it) without an intervening sequence point.
 *
 * No sanitizer detects this. The compiler does:
 *   GCC:   warning: operation on 'i' may be undefined [-Wsequence-point]
 *   Clang: warning: multiple unsequenced modifications to 'i' [-Wunsequenced]
 * Both are part of -Wall, so -Werror stops it. This file disables the
 * warnings to show that different compilers really produce different values.
 * No EMB-EXPECT marker: there is nothing for a sanitizer to report.
 */
#include <stdio.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunsequenced"
#else
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsequence-point"
#endif
static int demo(void) {
    int i = 1;
    i = i++ + ++i; /* UB: GCC and Clang disagree on the result */
    return i;
}
#if defined(__clang__)
#pragma clang diagnostic pop
#else
#pragma GCC diagnostic pop
#endif

int main(void) {
    printf("i = i++ + ++i gives %d with this compiler\n", demo());
    return 0;
}
