#include "api.h"

bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct,
                   pwm_cfg_t *out) {
    if (f_pwm == 0u || tick_hz == 0u || duty_pct > 100u || tick_hz > f_clk ||
        f_clk % tick_hz != 0u || tick_hz % f_pwm != 0u) {
        return false;
    }
    /* Bug was: both registers hold "divide by N" as N - 1 (the counter counts
     * 0..N-1), and the duty was taken from ARR instead of the period ARR + 1. */
    uint32_t prescale = f_clk / tick_hz;
    uint32_t period = tick_hz / f_pwm; /* counts per PWM period */
    if (prescale > 65536u || period > 65536u) {
        return false;
    }
    out->psc = prescale - 1u;
    out->arr = period - 1u;
    out->ccr = period * duty_pct / 100u; /* 100 % gives ARR + 1: always active */
    return true;
}
