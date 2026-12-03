/*
 * Solution 04 - Row and column sums of a 2D array
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * m[r][c] works because m points to whole rows: m + r skips r rows.
 * Both functions read memory in order (row by row), which is cache-friendly.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define ADC_CHANNELS 4

void row_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t *out) {
    for (size_t r = 0; r < rows; r++) {
        int32_t s = 0; /* 32-bit: four int16_t values can exceed 16 bits */
        for (size_t c = 0; c < ADC_CHANNELS; c++) {
            s += m[r][c];
        }
        out[r] = s;
    }
}

void col_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t out[ADC_CHANNELS]) {
    for (size_t c = 0; c < ADC_CHANNELS; c++) {
        out[c] = 0; /* also the right answer when rows == 0 */
    }
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < ADC_CHANNELS; c++) {
            out[c] += m[r][c];
        }
    }
}

/* ============ CHECKS (same as exercise.c) ============ */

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
