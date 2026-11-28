#ifndef Q15_FILTER_API_H
#define Q15_FILTER_API_H
#include <stdint.h>
int16_t q15_mul(int16_t a, int16_t b);
int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha);
#endif
