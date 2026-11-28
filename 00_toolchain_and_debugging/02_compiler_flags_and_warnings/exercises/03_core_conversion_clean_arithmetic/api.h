#ifndef CONVERSION_CLEAN_API_H
#define CONVERSION_CLEAN_API_H
#include <stddef.h>
#include <stdint.h>
uint16_t adc_to_mv(uint16_t raw, uint16_t vref_mv);
uint8_t checksum8(const uint8_t *p, size_t n);
int16_t q15_mul(int16_t a, int16_t b);
uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz);
#endif
