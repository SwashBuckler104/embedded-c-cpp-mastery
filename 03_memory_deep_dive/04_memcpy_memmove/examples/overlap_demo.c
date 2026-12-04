/*
 * overlap_demo.c - memcpy needs separate buffers; memmove handles any overlap
 *
 * memcpy's parameters are restrict-qualified: source and destination must
 * not overlap. memmove works for any overlap by choosing the copy direction.
 *
 *   shift right by 2 (dst > src, overlapping): copy BACKWARDS
 *     src:  [A B C D E F . .]       copying forwards would read C after it was
 *     dst:      [A B C D E F]       overwritten with A: result A B A B A B
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g overlap_demo.c -o overlap_demo && ./overlap_demo
 */
#include <stdio.h>
#include <string.h>

/* A naive forward byte copy, to show what goes wrong on overlap. */
static void forward_copy(char *dst, const char *src, size_t n) {
    for (size_t i = 0; i < n; i++) {
        dst[i] = src[i];
    }
}

int main(void) {
    printf("--- 1. A forward copy smears when shifting right ---\n");
    char smeared[9] = "ABCDEF..";
    forward_copy(smeared + 2, smeared, 6);
    printf("\"ABCDEF..\" -> \"%s\"  (each byte read after it was overwritten)\n", smeared);

    printf("\n--- 2. memmove picks the right direction ---\n");
    char right[9] = "ABCDEF..";
    memmove(right + 2, right, 6);
    printf("shift right: \"ABCDEF..\" -> \"%s\"  (copied backwards)\n", right);
    char left[9] = "..ABCDEF";
    memmove(left, left + 2, 6);
    printf("shift left:  \"..ABCDEF\" -> \"%s\"  (copied forwards; the old tail stays)\n", left);

    printf("\n--- 3. The everyday use: delete an element from an array ---\n");
    int q[5] = {10, 20, 30, 40, 50};
    /* delete index 1 by shifting the 3 elements after it one place left */
    memmove(&q[1], &q[2], 3 * sizeof q[0]);
    printf("{10, 20, 30, 40, 50} -> {%d, %d, %d, %d}  (and 4 elements are now valid)\n", q[0],
           q[1], q[2], q[3]);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A forward copy smears when shifting right ---
 *   "ABCDEF.." -> "ABABABAB"  (each byte read after it was overwritten)
 *
 *   --- 2. memmove picks the right direction ---
 *   shift right: "ABCDEF.." -> "ABABCDEF"  (copied backwards)
 *   shift left:  "..ABCDEF" -> "ABCDEFEF"  (copied forwards; the old tail stays)
 *
 *   --- 3. The everyday use: delete an element from an array ---
 *   {10, 20, 30, 40, 50} -> {10, 30, 40, 50}  (and 4 elements are now valid)
 */
