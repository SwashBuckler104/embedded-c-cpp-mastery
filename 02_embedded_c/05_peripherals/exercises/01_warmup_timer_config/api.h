#ifndef TIMER_CONFIG_API_H
#define TIMER_CONFIG_API_H
#include <stdbool.h>
#include <stdint.h>
bool timer_config(uint32_t f_clk, uint32_t f_target, uint32_t *psc, uint32_t *arr);
uint32_t pwm_ccr(uint32_t arr, uint32_t duty_permille);
#endif
