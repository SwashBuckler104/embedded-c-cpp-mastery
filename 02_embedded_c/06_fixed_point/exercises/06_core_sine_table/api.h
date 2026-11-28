#ifndef SINE_TABLE_API_H
#define SINE_TABLE_API_H
#include <stdint.h>
extern const int16_t kSinQuarter[65]; /* provided by the test */
int16_t sin_q15(uint16_t angle);
int16_t cos_q15(uint16_t angle);
#endif
