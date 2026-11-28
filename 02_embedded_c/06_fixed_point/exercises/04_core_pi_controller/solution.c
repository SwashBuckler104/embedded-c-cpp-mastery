#include "api.h"

static int32_t clamp(int64_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : (int32_t)v);
}

static int32_t mul_q16(int32_t a, int32_t b) {
    int64_t p = (int64_t)a * b;
    return clamp((p + 0x8000) >> 16, INT32_MIN, INT32_MAX); /* arithmetic shift: GCC/Clang */
}

void pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max) {
    c->kp = kp;
    c->ki = ki;
    c->out_min = out_min;
    c->out_max = out_max;
    c->integ = 0;
}

int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured) {
    int32_t e = clamp((int64_t)setpoint - measured, INT32_MIN, INT32_MAX);
    /* Anti-windup by clamping: the integrator never leaves the actuator range. */
    c->integ = clamp((int64_t)c->integ + mul_q16(c->ki, e), c->out_min, c->out_max);
    return clamp((int64_t)mul_q16(c->kp, e) + c->integ, c->out_min, c->out_max);
}

void pi_reset(pi_q16_t *c) { c->integ = 0; }
