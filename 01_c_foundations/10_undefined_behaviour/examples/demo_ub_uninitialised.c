/*
 * demo_ub_uninitialised.c - DELIBERATE undefined behaviour: reading an uninitialised local
 *
 * Reading an automatic (local) variable that was never assigned. The value
 * is whatever was on the stack before, so the bug moves around when
 * unrelated code changes.
 *
 * ASan and UBSan do NOT detect this. What does:
 *   - the compiler, sometimes: GCC -Wmaybe-uninitialized (only when optimising),
 *     Clang -Wsometimes-uninitialized (part of -Wall)
 *   - Valgrind: "Conditional jump or move depends on uninitialised value(s)"
 *   - Clang's MemorySanitizer: -fsanitize=memory (Clang only, x86-64 Linux)
 *
 * Build and run, then build with -O2 to get GCC's warning, and try Valgrind:
 *   gcc -std=c17 -Wall -Wextra -g -O0 demo_ub_uninitialised.c -o demo_ub_uninitialised && ./demo_ub_uninitialised
 *   gcc -std=c17 -Wall -Wextra -g -O2 demo_ub_uninitialised.c -o demo_ub_uninitialised
 *   valgrind ./demo_ub_uninitialised
 *
 * Expected warning (clang): -Wsometimes-uninitialized
 * No EMB-EXPECT marker: no sanitizer reports this, so the checker only builds it.
 */
#include <stdio.h>

__attribute__((noinline)) static int scale(int mode) {
    int factor; /* not set on every path */
    if (mode == 1) {
        factor = 10;
    } else if (mode == 2) {
        factor = 100;
    }
    return factor * 2; /* undefined when mode is neither 1 nor 2 */
}

int main(int argc, char **argv) {
    (void)argv;
    /* argc + 2 is 3 when run without arguments; the compiler can't know that. */
    printf("scale(3) = %d   (garbage: factor was never set)\n", scale(argc + 2));
    return 0;
}
