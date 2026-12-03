/*
 * Exercise 04 - core (20 min) - Row and column sums of a 2D array
 *
 * A 4-channel ADC fills int16_t samples[rows][4]: one row per scan,
 * one column per channel.
 *
 *              ch0  ch1  ch2  ch3
 *   scan 0  [   1,   2,   3,   4 ]
 *   scan 1  [ -10,  20, -30,  40 ]
 *   ...
 *
 * TASK
 *   row_sums(): out[r] = sum of row r, for every row.
 *   col_sums(): out[c] = sum of column c over all rows, for every channel.
 *
 *   The parameter type "const int16_t (*m)[ADC_CHANNELS]" means "pointer to a
 *   row of 4 samples". That is what a 2D array turns into when you pass it.
 *
 * RULES
 *   - rows may be 0. col_sums must then write zeros.
 *   - Add up in int32_t: a 16-bit sum overflows quickly.
 *   - Use m[r][c]. Don't cast m to a flat pointer.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define ADC_CHANNELS 4

/* ===================== YOUR CODE ===================== */

void row_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t *out) {
    /* TODO */
    (void)m;
    (void)rows;
    (void)out;
}

void col_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t out[ADC_CHANNELS]) {
    /* TODO */
    (void)m;
    (void)rows;
    (void)out;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static void check_value(long got, long want, const char *what) {
    const int ok = got == want;
    printf("%s  %-28s got %7ld, expected %7ld\n", ok ? "PASS" : "FAIL", what, got, want);
    if (!ok) {
        failures++;
    }
}

static const int16_t scan[3][ADC_CHANNELS] = {
    {1, 2, 3, 4},
    {-10, 20, -30, 40},
    {INT16_MAX, INT16_MAX, INT16_MIN, 0}, /* 32767, 32767, -32768, 0 */
};

int main(void) {
    int32_t rows_out[3] = {-1, -1, -1};
    row_sums(scan, 3, rows_out);
    check_value(rows_out[0], 10, "row 0");
    check_value(rows_out[1], 20, "row 1");
    check_value(rows_out[2], 32766, "row 2 (needs int32_t)");

    int32_t cols_out[ADC_CHANNELS] = {-1, -1, -1, -1};
    col_sums(scan, 3, cols_out);
    check_value(cols_out[0], 32758, "column 0");
    check_value(cols_out[1], 32789, "column 1");
    check_value(cols_out[2], -32795, "column 2");
    check_value(cols_out[3], 44, "column 3");

    int32_t untouched[1] = {123};
    row_sums(scan, 0, untouched);
    check_value(untouched[0], 123, "0 rows: row_sums writes nothing");

    int32_t zeros[ADC_CHANNELS] = {7, 7, 7, 7};
    col_sums(scan, 0, zeros);
    check_value(zeros[0] + zeros[1] + zeros[2] + zeros[3], 0, "0 rows: col_sums writes 0s");

    int32_t sub[2] = {0, 0};
    row_sums(scan + 1, 2, sub); /* start at row 1 */
    check_value(sub[0], 20, "scan + 1 starts at row 1");

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. m + 1 moves by sizeof(int16_t[4]) = 8 bytes: one whole row.
 *
 * 2. m[r][c] means (*(m + r))[c]. *(m + r) is row r, and [c] picks a column.
 *
 * 3. In col_sums, set out[] to zero first. Then loop over rows on the outside
 *    and columns on the inside. That reads memory in order, which is the
 *    fastest way for the cache.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why can't this function take int16_t **m?
 *   - How would you handle a channel count only known at run time?
 *     (Pass a flat const int16_t * plus a stride and use m[r * stride + c].)
 */
