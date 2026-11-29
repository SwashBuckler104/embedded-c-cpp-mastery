/*
 * demo_ub_use_after_realloc.c - DELIBERATE use after free: a pointer into a
 * buffer kept across realloc. When realloc moves the block, the old pointer
 * points into freed memory.
 *
 * ASan reports:
 *   ERROR: AddressSanitizer: heap-use-after-free ... WRITE of size 1
 * with three stacks: the bad access, the free (inside realloc), and the
 * original allocation. Without ASan the write lands in freed memory and the
 * new buffer silently lacks it.
 *
 * Fix: keep offsets (indices) into a growable buffer, never pointers.
 *
 * EMB-COMPILE-OPTIONS: -O0
 * EMB-EXPECT(asan-ubsan): heap-use-after-free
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
