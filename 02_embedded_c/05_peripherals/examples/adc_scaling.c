/*
 * adc_scaling.c - turning ADC counts into volts when the supply voltage moves
 *
 * A 12-bit ADC measures relative to VDDA, which can be anywhere in
 * 3.0-3.6 V on a battery-powered board. Many MCUs (STM32 for one) contain an
 * internal reference VREFINT (~1.21 V) and store, in factory-programmed
 * memory, the raw reading of VREFINT taken at VDDA = 3.0 V. Measuring VREFINT
 * now tells you the actual VDDA:
 *
 *   VDDA = 3000 mV * VREFINT_CAL / VREFINT_raw
 *   V_x  = VDDA * raw_x / 4095
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g adc_scaling.c -o adc_scaling && ./adc_scaling
 */
#include <stdint.h>
#include <stdio.h>

static uint32_t vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal) {
    return (3000u * vrefint_cal + vrefint_raw / 2u) / vrefint_raw; /* rounded */
}

static uint32_t channel_mv(uint16_t raw, uint32_t vdda) { return (vdda * raw + 2047u) / 4095u; }

int main(void) {
    const uint16_t cal = 1655; /* VREFINT reading at the factory's VDDA = 3.0 V */
    /* The battery sagged: VDDA is now 2.8 V. VREFINT is the same voltage, but it is
     * now a bigger share of the smaller full scale, so it reads higher. */
    uint16_t vrefint_now = (uint16_t)(1655u * 3000u / 2800u); /* 1773 */
    uint32_t vdda = vdda_mv(vrefint_now, cal);
    printf("VREFINT now reads %u, so VDDA = 3000 * %u / %u = %u mV\n", (unsigned)vrefint_now,
           (unsigned)cal, (unsigned)vrefint_now, (unsigned)vdda);
    /* A 1.400 V signal reads 2048 counts at VDDA = 2.8 V. */
    uint16_t raw = 2048;
    printf("raw %u with the measured VDDA = %u mV   (correct)\n", (unsigned)raw,
           (unsigned)channel_mv(raw, vdda));
    printf("raw %u assuming VDDA = 3300 mV  = %u mV   (wrong by 250 mV)\n", (unsigned)raw,
           (unsigned)channel_mv(raw, 3300));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   VREFINT now reads 1773, so VDDA = 3000 * 1655 / 1773 = 2800 mV
 *   raw 2048 with the measured VDDA = 1400 mV   (correct)
 *   raw 2048 assuming VDDA = 3300 mV  = 1650 mV   (wrong by 250 mV)
 */
