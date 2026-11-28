#include "api.h"

bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct,
                   pwm_cfg_t *out) {
    if (f_pwm == 0u || tick_hz == 0u || duty_pct > 100u || tick_hz > f_clk ||
        f_clk % tick_hz != 0u || tick_hz % f_pwm != 0u) {
        return false;
    }
    out->psc = f_clk / tick_hz;
    out->arr = tick_hz / f_pwm;
    out->ccr = out->arr * duty_pct / 100u;
    return out->psc <= 65536u && out->arr <= 65536u;
}
