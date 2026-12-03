/*
 * multidim_arrays.c - a 2D array is an array of rows, stored row by row
 *
 * uint8_t img[3][4] is 3 rows of 4 bytes, one after another in memory:
 *
 *   [r0c0 r0c1 r0c2 r0c3][r1c0 r1c1 r1c2 r1c3][r2c0 r2c1 r2c2 r2c3]
 *
 * It decays to a pointer to its first ROW (type uint8_t (*)[4]),
 * NOT to a pointer-to-pointer (uint8_t **).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g multidim_arrays.c -o multidim_arrays && ./multidim_arrays
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define ROWS 3
#define COLS 4

/* img[][COLS] here means "pointer to rows of COLS bytes". */
static uint32_t sum_image(const uint8_t img[][COLS], size_t rows) {
    uint32_t s = 0;
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < COLS; c++) {
            s += img[r][c];
        }
    }
    return s;
}

/* The same memory treated as one flat run of bytes: index = r * COLS + c. */
static uint32_t sum_flat(const uint8_t *pixels, size_t count) {
    uint32_t s = 0;
    for (size_t i = 0; i < count; i++) {
        s += pixels[i];
    }
    return s;
}

int main(void) {
    const uint8_t img[ROWS][COLS] = {
        {1, 2, 3, 4},
        {5, 6, 7, 8},
        {9, 10, 11, 12},
    };

    printf("--- 1. Layout: rows sit back to back ---\n");
    printf("sizeof img    = %zu  (3 rows x 4 bytes)\n", sizeof img);
    printf("sizeof img[0] = %zu   (one row)\n", sizeof img[0]);
    printf("&img[1][0] is %u bytes after &img[0][0]  (one row)\n",
           (unsigned)((uintptr_t)&img[1][0] - (uintptr_t)&img[0][0]));

    printf("\n--- 2. img decays to a pointer to a row ---\n");
    const uint8_t (*row)[COLS] = img; /* points at row 0 */
    printf("row + 1 moves %u bytes   (a whole row)\n",
           (unsigned)((uintptr_t)(row + 1) - (uintptr_t)row));
    printf("row[2][1]     = %u      (row 2, column 1)\n", (unsigned)row[2][1]);

    printf("\n--- 3. Two ways to walk the same memory ---\n");
    printf("sum_image(img, 3)        = %u\n", (unsigned)sum_image(img, ROWS));
    printf("sum_flat(&img[0][0], 12) = %u\n", (unsigned)sum_flat(&img[0][0], ROWS * COLS));

    printf("\n--- 4. An array of POINTERS is a different thing ---\n");
    /* Each row lives somewhere else and can have its own length.
     * main's argv looks like this. */
    static const uint8_t r0[] = {1, 2};
    static const uint8_t r1[] = {3, 4, 5};
    const uint8_t *const table[] = {r0, r1};
    printf("table[1][2]   = %u\n", (unsigned)table[1][2]);
    printf("sizeof table  = %zu  (2 pointers, not the data)\n", sizeof table);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Layout: rows sit back to back ---
 *   sizeof img    = 12  (3 rows x 4 bytes)
 *   sizeof img[0] = 4   (one row)
 *   &img[1][0] is 4 bytes after &img[0][0]  (one row)
 *
 *   --- 2. img decays to a pointer to a row ---
 *   row + 1 moves 4 bytes   (a whole row)
 *   row[2][1]     = 10      (row 2, column 1)
 *
 *   --- 3. Two ways to walk the same memory ---
 *   sum_image(img, 3)        = 78
 *   sum_flat(&img[0][0], 12) = 78
 *
 *   --- 4. An array of POINTERS is a different thing ---
 *   table[1][2]   = 5
 *   sizeof table  = 16  (2 pointers, not the data)
 */
