/*
 * Solution 03 - Conversion-clean sensor arithmetic
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint16_t adc_to_mv(uint16_t raw, uint16_t vref_mv) {
    uint32_t r = raw > 4095u ? 4095u : raw;
    uint32_t mv = (r * vref_mv + 4095u / 2u) / 4095u; /* <= 65535 because r <= 4095 */
    return (uint16_t)mv;                              /* safe: proven above */
}

uint8_t checksum8(const uint8_t *p, size_t n) {
    uint32_t sum = 0;
    for (size_t i = 0; i < n; i++) {
        sum += p[i];
    }
    return (uint8_t)(sum & 0xFFu); /* safe: masked to 8 bits */
}

int16_t q15_mul(int16_t a, int16_t b) {
    int32_t p = (int32_t)a * b;        /* fits: |p| <= 2^30 */
    int32_t r = (p + (1 << 14)) >> 15; /* round; arithmetic shift on GCC/Clang */
    if (r > INT16_MAX) {
        return INT16_MAX; /* only -32768 * -32768 gets here */
    }
    if (r < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)r; /* safe: clamped above */
}

uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz) {
    uint64_t ticks = ((uint64_t)ms * tick_hz + 999u) / 1000u; /* no overflow in 64 bits */
    return ticks > UINT32_MAX ? UINT32_MAX : (uint32_t)ticks; /* safe: compared first */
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

static void test_adc_to_mv_rounds_and_clamps(void) {
    check_eq((uintmax_t)adc_to_mv(0, 3300), 0, __LINE__);
    check_eq((uintmax_t)adc_to_mv(4095, 3300), 3300, __LINE__);
    check_eq((uintmax_t)adc_to_mv(2048, 3300), 1650, __LINE__); /* 1650.40 */
    check_eq((uintmax_t)adc_to_mv(1, 3300), 1, __LINE__);       /* 0.806 rounds up */
    check_eq((uintmax_t)adc_to_mv(4095, 65535), 65535, __LINE__);
    check_eq((uintmax_t)adc_to_mv(5000, 3300), 3300, __LINE__); /* out of range clamps */
}

static void test_checksum8_wraps(void) {
    const uint8_t d[] = {0xFF, 0x02, 0x10};
    check_eq((uintmax_t)checksum8(d, 3), 0x11, __LINE__);
    check_eq((uintmax_t)checksum8(d, 0), 0, __LINE__);
    uint8_t big[1000];
    for (int i = 0; i < 1000; i++) {
        big[i] = 0xFF;
    }
    check_eq((uintmax_t)checksum8(big, 1000), (uintmax_t)((1000u * 255u) & 0xFFu), __LINE__);
}

static void test_q15_mul_rounds_and_saturates(void) {
    check_eq((uintmax_t)q15_mul(16384, 16384), 8192, __LINE__);           /* 0.5 * 0.5 = 0.25 */
    check_eq((uintmax_t)q15_mul(-16384, 16384), (uintmax_t)((int16_t)-8192), __LINE__);
    check_eq((uintmax_t)q15_mul(32767, 32767), 32766, __LINE__);
    check_eq((uintmax_t)q15_mul(-32768, 32767), (uintmax_t)((int16_t)-32767), __LINE__);
    check_eq((uintmax_t)q15_mul(-32768, -32768), 32767, __LINE__);        /* +1.0 saturates */
    check_eq((uintmax_t)q15_mul(3, 16384), 2, __LINE__);                  /* 1.5 rounds up */
    check_eq((uintmax_t)q15_mul(0, -32768), 0, __LINE__);
}

static void test_ms_to_ticks_ceiling_and_saturation(void) {
    check_eq((uintmax_t)ms_to_ticks(10, 1000), 10, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(1, 100), 1, __LINE__);   /* 0.1 tick rounds up to 1 */
    check_eq((uintmax_t)ms_to_ticks(25, 100), 3, __LINE__);  /* 2.5 -> 3 */
    check_eq((uintmax_t)ms_to_ticks(0, 1000), 0, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(UINT32_MAX, 1000), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(UINT32_MAX, 32768), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)ms_to_ticks(4000000, 1000), 4000000, __LINE__);
}

int main(void) {
    run("adc to mv rounds and clamps", test_adc_to_mv_rounds_and_clamps);
    run("checksum8 wraps", test_checksum8_wraps);
    run("q15 mul rounds and saturates", test_q15_mul_rounds_and_saturates);
    run("ms to ticks ceiling and saturation", test_ms_to_ticks_ceiling_and_saturation);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
