/*
 * timer_and_baud_math.c - the arithmetic behind configuring two of the most
 * common peripherals. Both are "divide a clock by integers and accept a small
 * error", and both have an off-by-one in the register encoding.
 *
 *   timer:  f_update = f_clk / ((PSC + 1) * (ARR + 1))
 *           duty     = CCR / (ARR + 1)
 *   UART (STM32, oversampling by 16):  baud = f_clk / USARTDIV, USARTDIV = BRR / 16
 */
#include <stdint.h>

#include "emb_test.h"

/* 1 kHz PWM from an 84 MHz timer clock with 1000 steps of duty resolution:
 * (PSC + 1) * (ARR + 1) = 84 000 000 / 1000 = 84 000 = 84 * 1000. */
TEST(pwm_frequency_and_duty) {
    const uint32_t f_clk = 84000000u;
    const uint32_t psc = 84u - 1u;  /* timer counts at 1 MHz */
    const uint32_t arr = 1000u - 1u; /* 1000 counts per period */
    uint32_t f_pwm = f_clk / ((psc + 1u) * (arr + 1u));
    CHECK_EQ(f_pwm, 1000u);
    uint32_t ccr = 250u; /* high for 250 of 1000 counts */
    CHECK_EQ(ccr * 100u / (arr + 1u), 25u); /* 25 % duty */
}

/* UART: USARTDIV = f_clk / baud, programmed in 1/16 units (BRR = 16 * USARTDIV),
 * rounded to the nearest integer. The error must stay well below the ~2-3 %
 * the receiver tolerates. */
TEST(uart_baud_divisor_and_error) {
    const uint32_t f_clk = 42000000u; /* APB1 */
    const uint32_t baud = 115200u;
    uint32_t brr = (f_clk + baud / 2u) / baud; /* 16x oversampling folds the /16 and x16 */
    CHECK_EQ(brr, 365u);                     /* 0x16D: mantissa 22, fraction 13 */
    uint32_t actual = f_clk / brr;           /* 115068 baud */
    int32_t error_ppm = (int32_t)(((int64_t)actual - baud) * 1000000 / baud);
    CHECK(error_ppm > -2000 && error_ppm < 0); /* -0.11 % */
}
