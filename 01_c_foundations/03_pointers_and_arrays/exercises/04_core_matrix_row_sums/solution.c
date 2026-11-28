#include "api.h"

void row_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t *out) {
    for (size_t r = 0; r < rows; r++) {
        int32_t s = 0;
        for (size_t c = 0; c < ADC_CHANNELS; c++) {
            s += m[r][c];
        }
        out[r] = s;
    }
}

void col_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t out[ADC_CHANNELS]) {
    for (size_t c = 0; c < ADC_CHANNELS; c++) {
        out[c] = 0;
    }
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < ADC_CHANNELS; c++) {
            out[c] += m[r][c];
        }
    }
}
