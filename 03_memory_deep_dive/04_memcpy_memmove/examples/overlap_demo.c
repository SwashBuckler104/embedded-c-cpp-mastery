/*
 * overlap_demo.c - memcpy requires the source and destination NOT to overlap
 * (its parameters are restrict-qualified). memmove must work for any overlap,
 * which it does by choosing the copy direction.
 *
 *   shift right by 2 (dst > src, overlapping): copy BACKWARDS
 *     src:  [A B C D E F . .]       copying forwards would read C after it was
 *     dst:      [A B C D E F]       overwritten with A: result A B A B A B
 */
#include <string.h>

#include "emb_test.h"

/* A naive forward byte copy, to show what goes wrong on overlap. */
static void forward_copy(unsigned char *dst, const unsigned char *src, size_t n) {
    for (size_t i = 0; i < n; i++) {
        dst[i] = src[i];
    }
}

TEST(forward_copy_smears_on_right_shift) {
    unsigned char buf[9] = "ABCDEF..";
    forward_copy(buf + 2, buf, 6);
    CHECK_MEM(buf, "ABABABAB", 8); /* every byte read after being overwritten */
}

TEST(memmove_handles_both_directions) {
    char right[9] = "ABCDEF..";
    memmove(right + 2, right, 6);
    CHECK_MEM(right, "ABABCDEF", 8);

    char left[9] = "..ABCDEF";
    memmove(left, left + 2, 6);
    CHECK_MEM(left, "ABCDEFEF", 8);
}

TEST(removing_an_element_from_an_array) {
    /* The everyday use: delete index 1 by shifting the tail left. */
    int q[5] = {10, 20, 30, 40, 50};
    memmove(&q[1], &q[2], 3 * sizeof q[0]);
    const int want[4] = {10, 30, 40, 50};
    CHECK_MEM(q, want, sizeof want);
}
