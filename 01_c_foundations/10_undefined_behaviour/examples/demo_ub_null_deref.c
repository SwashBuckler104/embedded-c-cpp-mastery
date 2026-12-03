/*
 * demo_ub_null_deref.c - DELIBERATE undefined behaviour: dereferencing NULL
 *
 * UBSan reports:
 *   runtime error: load of null pointer of type 'int'
 * On Linux, address 0 is unmapped, so without sanitizers you get SIGSEGV.
 * On many Cortex-M parts address 0 is the start of flash (the vector table),
 * so reading *NULL quietly returns the initial stack pointer value. The bug
 * does not crash there. That's why embedded code can't rely on a fault.
 *
 * EMB-EXPECT(asan-ubsan): null pointer
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_null_deref.c -o demo_ub_null_deref && ./demo_ub_null_deref
 */
#include <stdio.h>

int main(void) {
    int *volatile p = NULL;
    printf("value: %d\n", *p); /* UB */
    return 0;
}
