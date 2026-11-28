#include "api.h"

bool timer_config(uint32_t f_clk, uint32_t f_target, uint32_t *psc, uint32_t *arr) {
    if (f_target == 0u || f_target > f_clk) {
        return false;
    }
    uint64_t n = ((uint64_t)f_clk + f_target / 2u) / f_target; /* total division ratio */
    if (n > 65536ull * 65536ull) {
        return false;
    }
    uint64_t p = (n + 65535u) / 65536u; /* smallest prescaler that lets ARR fit */
    if (p == 0u) {
        p = 1u;
    }
    uint64_t counts = (n + p / 2u) / p; /* ARR + 1, rounded */
    if (counts > 65536u) {
        counts = 65536u;
    }
    *psc = (uint32_t)(p - 1u);
    *arr = (uint32_t)(counts - 1u);
    return true;
}

uint32_t pwm_ccr(uint32_t arr, uint32_t duty_permille) {
    return (uint32_t)(((uint64_t)duty_permille * (arr + 1u) + 500u) / 1000u);
}
