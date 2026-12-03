/*
 * Exercise 04 - core (25 min) - More ADC resolution by oversampling, and supply-independent volts
 *
 * Two standard ADC techniques for a 12-bit converter on a battery-powered board:
 *
 * 1. Oversampling and decimation. Summing 4^k samples and shifting right by k gives k extra
 *    bits of resolution (if the signal carries a little noise, at least 1 LSB, which dithers
 *    it). 16 samples give a 14-bit result, and 256 samples a 16-bit one.
 * 2. VREFINT calibration. The ADC measures relative to VDDA, which drifts with the battery. The
 *    MCU stores the reading of its internal reference taken at the factory with VDDA = 3000 mV
 *    (VREFINT_CAL). Measuring the reference now gives VDDA = 3000 * VREFINT_CAL / VREFINT_raw.
 *
 *     // Sum 4^extra_bits samples and shift right by extra_bits: a (12 + extra_bits)-bit result.
 *     // extra_bits is 0..4 (up to 256 samples).
 *     uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits);
 *
 *     uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal);          // rounded
 *     // raw of a bits-wide result, rounded
 *     uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv);
 *
 * Expected complexity: O(4^extra_bits) and O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits) {
    /* TODO */
    (void)extra_bits;
    return samples[0];
}

uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal) {
    /* TODO */
    (void)vrefint_raw;
    (void)vrefint_cal;
    return 3300; /* the classic assumption */
}

uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv) {
    /* TODO */
    return raw * vdda_mv >> bits;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_oversampling_adds_bits(void) {
    uint16_t s[256];
    for (int i = 0; i < 256; i++) {
        s[i] = 2048;
    }
    check_eq((uintmax_t)adc_oversample(s, 0), 2048, __LINE__);
    check_eq((uintmax_t)adc_oversample(s, 1), 4096, __LINE__);  /* 13-bit result */
    check_eq((uintmax_t)adc_oversample(s, 2), 8192, __LINE__);  /* 14-bit */
    check_eq((uintmax_t)adc_oversample(s, 4), 32768, __LINE__); /* 16-bit */
    /* a signal between two codes: half the samples 1000, half 1001 */
    for (int i = 0; i < 16; i++) {
        s[i] = (uint16_t)(1000 + (i & 1));
    }
    check_eq((uintmax_t)adc_oversample(s, 2), 4002, __LINE__); /* 1000.5 in 14-bit units: 4002 */
    for (int i = 0; i < 256; i++) {
        s[i] = 4095;
    }
    /* full scale of a 16-bit result, minus 15 */
    check_eq((uintmax_t)adc_oversample(s, 4), 65520, __LINE__);
}

static void test_vdda_from_vrefint(void) {
    check_eq((uintmax_t)adc_vdda_mv(1655, 1655), 3000, __LINE__);
    check_eq((uintmax_t)adc_vdda_mv(1773, 1655), 2800, __LINE__);
    check_eq((uintmax_t)adc_vdda_mv(1505, 1655), 3299, __LINE__);
    check_eq((uintmax_t)adc_vdda_mv(0, 1655), 0, __LINE__);
}

static void test_counts_to_millivolts(void) {
    check_eq((uintmax_t)adc_to_mv(0, 12, 3300), 0, __LINE__);
    check_eq((uintmax_t)adc_to_mv(4095, 12, 3300), 3300, __LINE__);
    check_eq((uintmax_t)adc_to_mv(2048, 12, 2800), 1400, __LINE__);
    check_eq((uintmax_t)adc_to_mv(65535, 16, 3000), 3000, __LINE__);
    check_eq((uintmax_t)adc_to_mv(8192, 14, 3300), 1650, __LINE__);
}

int main(void) {
    run("oversampling adds bits", test_oversampling_adds_bits);
    run("vdda from vrefint", test_vdda_from_vrefint);
    run("counts to millivolts", test_counts_to_millivolts);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. 4^k samples is 1u << (2 * k). Sum into a uint32_t: 256 x 4095 fits easily.
 *
 * 2. Full scale of a bits-wide result is (1 << bits) - 1, not 1 << bits.
 *
 * 3. Round with half the divisor: (vdda * raw + full / 2) / full, computed in 64 bits (a 16-bit
 *    raw times 3600 mV is fine in 32 bits, but be general).
 */
