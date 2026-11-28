#ifndef ADC_OVERSAMPLE_API_H
#define ADC_OVERSAMPLE_API_H
#include <stdint.h>
uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits);
uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal);
uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv);
#endif
