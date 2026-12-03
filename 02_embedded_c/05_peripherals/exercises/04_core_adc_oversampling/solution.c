/*
 * Solution 04 - More ADC resolution by oversampling, and supply-independent volts
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits) {
    uint32_t n = 1u << (2u * extra_bits); /* 4^k samples */
    uint32_t sum = 0;
    for (uint32_t i = 0; i < n; i++) {
        sum += samples[i];
    }
    return sum >> extra_bits; /* decimate: k extra bits remain */
}

uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal) {
    if (vrefint_raw == 0u) {
        return 0u;
    }
    return (uint32_t)((3000ull * vrefint_cal + vrefint_raw / 2u) / vrefint_raw);
}

uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv) {
    uint64_t full = (1ull << bits) - 1u;
    return (uint32_t)(((uint64_t)vdda_mv * raw + full / 2u) / full);
}

/* ============ CHECKS (same as exercise.c) ============ */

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
