#include "api.h"

void pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max) {
    c->kp = kp;
    c->ki = ki;
    c->out_min = out_min;
    c->out_max = out_max;
    c->integ = 0;
}

int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured) {
    /* TODO: no anti-windup, no saturation, 32-bit overflow */
    int32_t e = setpoint - measured;
    c->integ += (int32_t)(((int64_t)c->ki * e) >> 16);
    return (int32_t)(((int64_t)c->kp * e) >> 16) + c->integ;
}

void pi_reset(pi_q16_t *c) { c->integ = 0; }
