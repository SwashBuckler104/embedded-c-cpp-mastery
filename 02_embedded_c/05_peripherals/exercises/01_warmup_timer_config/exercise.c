#include "api.h"

bool timer_config(uint32_t f_clk, uint32_t f_target, uint32_t *psc, uint32_t *arr) {
    /* TODO */
    (void)f_clk;
    (void)f_target;
    *psc = 0;
    *arr = 0;
    return false;
}

uint32_t pwm_ccr(uint32_t arr, uint32_t duty_permille) {
    /* TODO */
    return duty_permille * arr / 1000u;
}
