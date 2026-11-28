#ifndef MATRIX_ROW_SUMS_API_H
#define MATRIX_ROW_SUMS_API_H
#include <stddef.h>
#include <stdint.h>
#define ADC_CHANNELS 4
void row_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t *out);
void col_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t out[ADC_CHANNELS]);
#endif
