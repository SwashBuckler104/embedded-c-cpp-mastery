/*
 * demo_ub_use_after_realloc.c - DELIBERATE undefined behaviour: a pointer kept across realloc
 *
 * A pointer into a buffer kept across realloc: a use after free. When
 * realloc moves the block, the old pointer points into freed memory.
 *
 * ASan reports:
 *   ERROR: AddressSanitizer: heap-use-after-free ... WRITE of size 1
 * with three stacks: the bad access, the free (inside realloc), and the
 * original allocation. Without ASan the write lands in freed memory and the
 * new buffer silently lacks it.
 *
 * Fix: keep offsets (indices) into a growable buffer, never pointers.
 *
 * EMB-EXTRA-FLAGS: -O0
 * EMB-EXPECT(asan-ubsan): heap-use-after-free
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_use_after_realloc.c -o demo_ub_use_after_realloc && ./demo_ub_use_after_realloc
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char *buf = malloc(8);
    if (buf == NULL) {
        return 1;
    }
    strcpy(buf, "abc");
    char *cursor = buf + 3; /* "where the next byte goes" */
    char *bigger = realloc(buf, 4096); /* large enough that the block moves */
    if (bigger == NULL) {
        free(buf);
        return 1;
    }
    *cursor = 'd'; /* BUG: cursor still points into the old block */
    printf("%s\n", bigger);
    free(bigger);
    return 0;
}
