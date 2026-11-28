/*
 * adc_scaling.c - turning ADC counts into volts when you don't trust the
 * supply. A 12-bit ADC measures relative to VDDA, which can be anywhere in
 * 3.0-3.6 V on a battery-powered board. Many MCUs (STM32 for one) contain an
 * internal reference VREFINT (~1.21 V) and store, in factory-programmed
 * memory, the raw reading of VREFINT taken at VDDA = 3.0 V. Measuring VREFINT
 * now tells you the actual VDDA:
 *
 *   VDDA = 3000 mV * VREFINT_CAL / VREFINT_raw
 *   V_x  = VDDA * raw_x / 4095
 */
#include <stdint.h>

#include "emb_test.h"

static uint32_t vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal) {
    return (3000u * vrefint_cal + vrefint_raw / 2u) / vrefint_raw; /* rounded */
}

static uint32_t channel_mv(uint16_t raw, uint32_t vdda) { return (vdda * raw + 2047u) / 4095u; }

TEST(supply_independent_measurement) {
    const uint16_t cal = 1655; /* VREFINT reading at the factory's VDDA = 3.0 V */
    /* Battery sagged: VDDA is now 2.8 V, so VREFINT reads higher (same volts, smaller full scale). */
    uint16_t vrefint_now = (uint16_t)(1655u * 3000u / 2800u); /* 1773 */
    uint32_t vdda = vdda_mv(vrefint_now, cal);
    CHECK(vdda >= 2799 && vdda <= 2801);
    /* A 1.400 V signal reads 2048 counts at 2.8 V; assuming 3.3 V would report 1.650 V. */
    uint16_t raw = 2048;
    CHECK(channel_mv(raw, vdda) >= 1399 && channel_mv(raw, vdda) <= 1401);
    CHECK_EQ(channel_mv(raw, 3300), 1650);
}
