#include "api.h"

int16_t q15_mul(int16_t a, int16_t b) { return (int16_t)(((int32_t)a * b) >> 16); }

int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha) {
    int16_t diff = (int16_t)(x - *state);
    *state = (int16_t)(*state + q15_mul(alpha, diff));
    return *state;
}
