/*
 * demo_ub_use_after_free.c - DELIBERATE undefined behaviour: reading heap
 * memory after free().
 *
 * ASan reports:
 *   ERROR: AddressSanitizer: heap-use-after-free ... READ of size 4
 * with three stack traces: the bad access, where it was freed, and where it
 * was allocated. Without ASan the read usually returns stale data or
 * allocator metadata, so the program appears to work.
 *
 * EMB-EXPECT(asan-ubsan): heap-use-after-free
 */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *volatile p = malloc(4 * sizeof *p);
    if (p == NULL) {
        return 1;
    }
    p[0] = 42;
    free(p);
    printf("after free: %d\n", p[0]); /* UB */
    return 0;
}
