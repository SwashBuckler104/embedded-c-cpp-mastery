#include "api.h"

uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits) {
    uint32_t n = 1u << (2u * extra_bits); /* 4^k samples */
    uint32_t sum = 0;
    for (uint32_t i = 0; i < n; i++) {
        sum += samples[i];
    }
    return sum >> extra_bits; /* decimate: k extra bits remain */
}

uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal) {
    if (vrefint_raw == 0u) {
        return 0u;
    }
    return (uint32_t)((3000ull * vrefint_cal + vrefint_raw / 2u) / vrefint_raw);
}

uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv) {
    uint64_t full = (1ull << bits) - 1u;
    return (uint32_t)(((uint64_t)vdda_mv * raw + full / 2u) / full);
}
