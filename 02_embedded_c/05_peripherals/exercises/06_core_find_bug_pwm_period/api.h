#ifndef PWM_PERIOD_API_H
#define PWM_PERIOD_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint32_t psc, arr, ccr;
} pwm_cfg_t;
bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct,
                   pwm_cfg_t *out);
#endif
