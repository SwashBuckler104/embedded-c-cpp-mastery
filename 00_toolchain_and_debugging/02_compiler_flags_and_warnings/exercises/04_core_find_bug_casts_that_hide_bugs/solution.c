/*
 * Solution 04 - Find the bug: the casts that silenced the warnings
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s) {
    /* Bug was: (uint8_t)strlen(s) silently truncated long strings (300 -> 44),
     * and (int)cap turned large capacities negative. Keep size_t until the
     * value is checked, then narrow with a cast that is provably safe. */
    size_t len = strlen(s);
    if (len > 255u || cap < 2u || len > cap - 2u) {
        return 0;
    }
    out[0] = type;
    out[1] = (uint8_t)len; /* safe: len <= 255 checked above */
    memcpy(out + 2, s, len);
    return len + 2u;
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

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_short_string(void) {
    uint8_t buf[16];
    check_eq((uintmax_t)tlv_put_string(buf, sizeof buf, 0x21, "imu0"), 6, __LINE__);
    check_eq((uintmax_t)buf[0], 0x21, __LINE__);
    check_eq((uintmax_t)buf[1], 4, __LINE__);
    check_mem(buf + 2, "imu0", 4, __LINE__);
}

static void test_exact_fit_and_too_small(void) {
    uint8_t buf[6];
    check_eq((uintmax_t)tlv_put_string(buf, 6, 1, "abcd"), 6, __LINE__);
    check_eq((uintmax_t)tlv_put_string(buf, 5, 1, "abcd"), 0, __LINE__);
    check_eq((uintmax_t)tlv_put_string(buf, 1, 1, ""), 0, __LINE__);
    check_eq((uintmax_t)tlv_put_string(buf, 2, 1, ""), 2, __LINE__);
}

static void test_longest_allowed_and_too_long(void) {
    static uint8_t buf[512];
    char s[301];
    memset(s, 'd', 255);
    s[255] = '\0';
    check_eq((uintmax_t)tlv_put_string(buf, sizeof buf, 7, s), 257, __LINE__);
    check_eq((uintmax_t)buf[1], 255, __LINE__);
    memset(s, 'd', 300);
    s[300] = '\0';
    /* 300 must not be truncated to 300 - 256 = 44 */
    check_eq((uintmax_t)tlv_put_string(buf, sizeof buf, 7, s), 0, __LINE__);
}

static void test_huge_capacity_is_not_negative(void) {
    static uint8_t buf[64];
    /* The caller streams into a large mapped region and passes its size. */
    check_eq((uintmax_t)tlv_put_string(buf, SIZE_MAX, 3, "ok"), 4, __LINE__);
    check_eq((uintmax_t)tlv_put_string(buf, (size_t)INT32_MAX + 10u, 3, "ok"), 4, __LINE__);
}

int main(void) {
    run("short string", test_short_string);
    run("exact fit and too small", test_exact_fit_and_too_small);
    run("longest allowed and too long", test_longest_allowed_and_too_long);
    run("huge capacity is not negative", test_huge_capacity_is_not_negative);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
