#ifndef FLOAT_BITS_API_H
#define FLOAT_BITS_API_H
#include <stdint.h>
uint32_t f32_to_bits(float f);
float bits_to_f32(uint32_t u);
uint64_t f64_to_bits(double d);
float f32_negate_bits(float f);
#endif
