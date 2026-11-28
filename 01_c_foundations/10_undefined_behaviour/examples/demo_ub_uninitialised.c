/*
 * demo_ub_uninitialised.c - DELIBERATE undefined behaviour: reading an
 * automatic variable that was never assigned.
 *
 * ASan and UBSan do NOT detect this. Tools that do:
 *   - Clang's MemorySanitizer (-fsanitize=memory, Clang only, x86-64 Linux)
 *   - Valgrind memcheck ("Conditional jump depends on uninitialised value")
 *   - the compiler, sometimes: -Wmaybe-uninitialized / -Wuninitialized
 * The value you get depends on what was on the stack before, so the bug
 * moves around with unrelated code changes. No EMB-EXPECT marker.
 */
#include <stdio.h>

#include "emb/compiler.h"

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wsometimes-uninitialized"
#pragma clang diagnostic ignored "-Wuninitialized"
#else
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wuninitialized"
#endif
EMB_NOINLINE static int scale(int mode) {
    int factor;            /* not initialised on every path */
    if (mode == 1) {
        factor = 10;
    } else if (mode == 2) {
        factor = 100;
    }
    return factor * 2;     /* UB when mode is neither 1 nor 2 */
}

int main(int argc, char **argv) {
    (void)argv;
    printf("scale(3) = %d (garbage)\n", scale(argc + 2));
    return 0;
}
