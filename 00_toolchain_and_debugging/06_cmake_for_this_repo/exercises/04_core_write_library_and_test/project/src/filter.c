#include "filter.h"

void lowpass_init(lowpass_t *f, int32_t alpha_q16, int32_t initial) {
    f->alpha = alpha_q16;
    f->state = initial * 65536;
}

int32_t lowpass_step(lowpass_t *f, int32_t x) {
    int64_t diff = (int64_t)x * 65536 - f->state;
    f->state += (int32_t)((diff * f->alpha) / 65536);
    return f->state / 65536;
}
