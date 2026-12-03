/*
 * demo_ub_out_of_bounds.c - DELIBERATE undefined behaviour: writing past an array
 *
 * The classic off-by-one: writing one element past the end of a stack array.
 *
 * ASan reports:
 *   ERROR: AddressSanitizer: stack-buffer-overflow ... WRITE of size 4
 * and shows which variable's redzone was hit. Without ASan the write lands
 * on whatever the compiler placed next: another local, the saved frame
 * pointer or the return address.
 *
 * With ASan and UBSan both enabled, whichever check runs first reports it,
 * and that depends on the compiler and optimisation level:
 *   Clang:      ASan  "stack-buffer-overflow ... WRITE of size 4"
 *   GCC -O2:    UBSan "store to address ... with insufficient space for an
 *               object of type 'int'"  (-fsanitize=object-size)
 *   direct buf[i] indexing: UBSan "index 8 out of bounds for type 'int [8]'"
 *               (-fsanitize=bounds, only when the array type is visible)
 * All three are the same bug, caught by different instrumentation.
 *
 * EMB-EXPECT(asan-ubsan): stack-buffer-overflow|insufficient space|out of bounds
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_out_of_bounds.c -o demo_ub_out_of_bounds && ./demo_ub_out_of_bounds
 */
#include <stdio.h>

int main(int argc, char **argv) {
    (void)argv;
    int buf[8];
    int *p = buf;
    volatile int n = 8 + (argc - 1); /* 8 when run with no arguments */
    for (int i = 0; i <= n; i++) {   /* <= : one iteration too many */
        p[i] = i;
    }
    printf("buf[0] = %d\n", buf[0]);
    return 0;
}
