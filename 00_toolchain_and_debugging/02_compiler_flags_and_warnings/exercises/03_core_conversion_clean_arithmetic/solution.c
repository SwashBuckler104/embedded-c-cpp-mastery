#include "api.h"

uint16_t adc_to_mv(uint16_t raw, uint16_t vref_mv) {
    uint32_t r = raw > 4095u ? 4095u : raw;
    uint32_t mv = (r * vref_mv + 4095u / 2u) / 4095u; /* <= 65535 because r <= 4095 */
    return (uint16_t)mv;                              /* safe: proven above */
}

uint8_t checksum8(const uint8_t *p, size_t n) {
    uint32_t sum = 0;
    for (size_t i = 0; i < n; i++) {
        sum += p[i];
    }
    return (uint8_t)(sum & 0xFFu); /* safe: masked to 8 bits */
}

int16_t q15_mul(int16_t a, int16_t b) {
    int32_t p = (int32_t)a * b;        /* fits: |p| <= 2^30 */
    int32_t r = (p + (1 << 14)) >> 15; /* round; arithmetic shift on GCC/Clang */
    if (r > INT16_MAX) {
        return INT16_MAX; /* only -32768 * -32768 gets here */
    }
    if (r < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)r; /* safe: clamped above */
}

uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz) {
    uint64_t ticks = ((uint64_t)ms * tick_hz + 999u) / 1000u; /* no overflow in 64 bits */
    return ticks > UINT32_MAX ? UINT32_MAX : (uint32_t)ticks; /* safe: compared first */
}
