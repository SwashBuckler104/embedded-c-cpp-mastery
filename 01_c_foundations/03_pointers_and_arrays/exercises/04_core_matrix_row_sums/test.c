#include "api.h"
#include "emb_test.h"

static const int16_t kScan[3][ADC_CHANNELS] = {
    {1, 2, 3, 4},
    {-10, 20, -30, 40},
    {INT16_MAX, INT16_MAX, INT16_MIN, 0},
};

TEST(row_sums_values) {
    int32_t out[3] = {-1, -1, -1};
    row_sums(kScan, 3, out);
    CHECK_EQ(out[0], 10);
    CHECK_EQ(out[1], 20);
    CHECK_EQ(out[2], 2 * INT16_MAX + INT16_MIN); /* needs 32-bit accumulation */
}

TEST(col_sums_values) {
    int32_t out[ADC_CHANNELS] = {-1, -1, -1, -1};
    col_sums(kScan, 3, out);
    CHECK_EQ(out[0], 1 - 10 + INT16_MAX);
    CHECK_EQ(out[1], 22 + INT16_MAX);
    CHECK_EQ(out[2], -27 + INT16_MIN);
    CHECK_EQ(out[3], 44);
}

TEST(zero_rows) {
    int32_t rows_out[1] = {123};
    int32_t cols_out[ADC_CHANNELS] = {7, 7, 7, 7};
    row_sums(kScan, 0, rows_out);
    col_sums(kScan, 0, cols_out);
    CHECK_EQ(rows_out[0], 123); /* untouched */
    for (int c = 0; c < ADC_CHANNELS; c++) {
        CHECK_EQ(cols_out[c], 0);
    }
}

TEST(subblock_via_pointer_arithmetic) {
    int32_t out[2];
    row_sums(kScan + 1, 2, out); /* rows 1 and 2 only */
    CHECK_EQ(out[0], 20);
}
