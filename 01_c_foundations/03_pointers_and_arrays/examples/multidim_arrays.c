/*
 * multidim_arrays.c - a 2D array is an array of arrays laid out row by row.
 * It decays to a pointer to its first ROW, not to a pointer-to-pointer.
 */
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

#define ROWS 3
#define COLS 4

/* All three spellings declare the same parameter type: uint8_t (*)[COLS]. */
static uint32_t sum_image(const uint8_t img[][COLS], size_t rows) {
    uint32_t s = 0;
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < COLS; c++) {
            s += img[r][c];
        }
    }
    return s;
}

/* Same memory seen as one flat run of bytes: index = r * COLS + c. */
static uint32_t sum_flat(const uint8_t *pixels, size_t count) {
    uint32_t s = 0;
    for (size_t i = 0; i < count; i++) {
        s += pixels[i];
    }
    return s;
}

TEST(row_major_layout) {
    uint8_t img[ROWS][COLS] = {
        {1, 2, 3, 4},
        {5, 6, 7, 8},
        {9, 10, 11, 12},
    };
    /* &img[1][0] is exactly COLS bytes after &img[0][0]. */
    CHECK_EQ((uintptr_t)&img[1][0] - (uintptr_t)&img[0][0], COLS);
    CHECK_EQ(sizeof img, ROWS * COLS);
    CHECK_EQ(sizeof img[0], COLS); /* one row */

    uint8_t (*row)[COLS] = img;    /* decays to pointer to first row */
    CHECK_EQ((*(row + 2))[1], 10);

    CHECK_EQ(sum_image((const uint8_t (*)[COLS])img, ROWS), 78);
    CHECK_EQ(sum_flat(&img[0][0], ROWS * COLS), 78);
}

TEST(array_of_pointers_is_different) {
    /* A "jagged" table: an array of pointers to separate arrays. This is what
     * argv looks like. Each row can have its own length, and the rows are
     * not contiguous. */
    static const uint8_t r0[] = {1, 2};
    static const uint8_t r1[] = {3, 4, 5};
    const uint8_t *const table[] = {r0, r1};
    CHECK_EQ(table[1][2], 5);
    CHECK_EQ(sizeof table, 2 * sizeof(void *));
}
