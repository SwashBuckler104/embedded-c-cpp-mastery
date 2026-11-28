#include "api.h"

uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits) {
    /* TODO */
    (void)extra_bits;
    return samples[0];
}

uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal) {
    /* TODO */
    (void)vrefint_raw;
    (void)vrefint_cal;
    return 3300; /* the classic assumption */
}

uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv) {
    /* TODO */
    return raw * vdda_mv >> bits;
}
