#ifndef FILTER_H
#define FILTER_H
#include <stdint.h>

typedef struct {
    int32_t state; /* Q16 */
    int32_t alpha; /* Q16, 0..65536 */
} lowpass_t;

void lowpass_init(lowpass_t *f, int32_t alpha_q16, int32_t initial);
int32_t lowpass_step(lowpass_t *f, int32_t x);
#endif
