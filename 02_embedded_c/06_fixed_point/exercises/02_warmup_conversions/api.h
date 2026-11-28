#ifndef Q_CONVERT_API_H
#define Q_CONVERT_API_H
#include <stdint.h>
int16_t float_to_q15(float x);
float q15_to_float(int16_t q);
int32_t float_to_q16(float x);
int32_t q15_to_q16(int16_t q);
int16_t q16_to_q15(int32_t q);
#endif
