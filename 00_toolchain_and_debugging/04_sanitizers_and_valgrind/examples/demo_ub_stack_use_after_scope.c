/*
 * demo_ub_stack_use_after_scope.c - DELIBERATE undefined behaviour: a local used after its scope
 * A pointer to a block-scope variable outlives the block. The storage is
 * reused for the next block's locals, so the read returns someone else's
 * data. ASan poisons a variable's slot when its scope ends:
 *
 *   ERROR: AddressSanitizer: stack-use-after-scope on address 0x...
 *   READ of size 4 at 0x... thread T0
 *
 * Built at -O0 (marker below): at -O2 the compiler may delete an allocation
 * whose result is never used, or merge stack slots, and then there is no bug
 * left at run time for the sanitizer to see. That is legal, and it is why a
 * sanitizer run never proves the absence of a bug in other builds.
 * EMB-EXTRA-FLAGS: -O0
 *
 * EMB-EXPECT(asan-ubsan): stack-use-after-scope
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_stack_use_after_scope.c -o demo_ub_stack_use_after_scope && ./demo_ub_stack_use_after_scope
 */
#include <stdio.h>

int main(void) {
    const int *latest = NULL;
    for (int i = 0; i < 3; i++) {
        int sample = i * 100; /* lives only for one iteration */
        latest = &sample;
    }
    printf("latest = %d\n", *latest); /* UB: sample's scope has ended */
    return 0;
}
