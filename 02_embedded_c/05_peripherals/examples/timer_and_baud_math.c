/*
 * timer_and_baud_math.c - the arithmetic behind configuring a timer and a UART
 *
 * Both are "divide a clock by integers and accept a small error", and both
 * have an off-by-one in how the register encodes the divider.
 *
 *   timer:  f_update = f_clk / ((PSC + 1) * (ARR + 1))
 *           duty     = CCR / (ARR + 1)
 *   UART (STM32, oversampling by 16):  baud = f_clk / USARTDIV, USARTDIV = BRR / 16
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g timer_and_baud_math.c -o timer_and_baud_math && ./timer_and_baud_math
 */
#include <stdint.h>
#include <stdio.h>

/* 1 kHz PWM from an 84 MHz timer clock with 1000 steps of duty resolution:
 * (PSC + 1) * (ARR + 1) = 84 000 000 / 1000 = 84 000 = 84 * 1000. */

/* UART: USARTDIV = f_clk / baud, programmed in 1/16 units (BRR = 16 * USARTDIV),
 * rounded to the nearest integer. The error must stay well below the ~2-3 %
 * the receiver tolerates. */

int main(void) {
    printf("--- 1. PWM frequency and duty cycle ---\n");
    /* 1 kHz PWM from an 84 MHz timer clock with 1000 steps of duty resolution:
     * (PSC + 1) * (ARR + 1) = 84 000 000 / 1000 = 84 000 = 84 * 1000. */
    const uint32_t f_clk = 84000000u;
    const uint32_t psc = 84u - 1u;   /* the timer counts at 1 MHz */
    const uint32_t arr = 1000u - 1u; /* 1000 counts per period */
    printf("PSC = %u, ARR = %u   (both written as the divider minus 1)\n", (unsigned)psc,
           (unsigned)arr);
    printf("f_pwm = 84 MHz / (84 * 1000) = %u Hz\n", (unsigned)(f_clk / ((psc + 1u) * (arr + 1u))));
    uint32_t ccr = 250u; /* output high for 250 of the 1000 counts */
    printf("CCR = %u gives a duty of %u %%\n", (unsigned)ccr, (unsigned)(ccr * 100u / (arr + 1u)));

    printf("\n--- 2. UART baud-rate divider and its error ---\n");
    /* USARTDIV = f_clk / baud, programmed in 1/16 units (BRR = 16 * USARTDIV) and
     * rounded to the nearest integer. The error must stay well below the 2-3 %
     * a receiver tolerates. */
    const uint32_t f_apb = 42000000u; /* APB1 */
    const uint32_t baud = 115200u;
    uint32_t brr = (f_apb + baud / 2u) / baud; /* with 16x oversampling the /16 and x16 cancel */
    uint32_t actual = f_apb / brr;
    int32_t error_ppm = (int32_t)(((int64_t)actual - baud) * 1000000 / baud);
    printf("BRR = %u (0x%X)   (mantissa %u, fraction %u/16)\n", (unsigned)brr, (unsigned)brr,
           (unsigned)(brr >> 4), (unsigned)(brr & 0xFu));
    printf("actual baud = %u, error = %d ppm   (-0.11 %%: fine)\n", (unsigned)actual,
           (int)error_ppm);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. PWM frequency and duty cycle ---
 *   PSC = 83, ARR = 999   (both written as the divider minus 1)
 *   f_pwm = 84 MHz / (84 * 1000) = 1000 Hz
 *   CCR = 250 gives a duty of 25 %
 *
 *   --- 2. UART baud-rate divider and its error ---
 *   BRR = 365 (0x16D)   (mantissa 22, fraction 13/16)
 *   actual baud = 115068, error = -1145 ppm   (-0.11 %: fine)
 */
