/*
 * Exercise 04 - core (15-20 min) - Find the bug: the casts that silenced the warnings
 *
 * A telemetry encoder writes strings as type-length-value records: [type u8][len u8][bytes...].
 * When the team turned on -Wconversion -Wsign-conversion, this function produced two warnings,
 * and someone "fixed" them by adding casts. It still passes the original tests, which only used
 * short strings and small buffers.
 *
 * A 300-character device description now goes out as a corrupt 44-byte record, and with a huge
 * cap the function refuses everything. Find both bugs in exercise.c, and fix them by choosing
 * the right types and checks, not with different casts.
 *
 *     // Append [type][len][bytes] at out (cap bytes available). Returns the number of bytes
 *     // written, or 0 if the string is longer than 255 or the record doesn't fit.
 *     size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s) {
    uint8_t len = (uint8_t)strlen(s); /* cast added to silence -Wconversion */
    if ((int)cap < len + 2) {         /* cast added to silence -Wsign-compare */
        return 0;
    }
    out[0] = type;
    out[1] = len;
    memcpy(out + 2, s, len);
    return (size_t)len + 2u;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Look at each cast and ask: what values can the expression have, and do they all fit in the
 *    target type?
 *
 * 2. (uint8_t)strlen(s) turns 300 into 44. (int)cap turns a size_t above INT_MAX into a negative
 *    number.
 *
 * 3. Keep lengths as size_t until you've checked they fit: if (len > 255 || len + 2 > cap) return
 *    0;. Only then narrow ((uint8_t)len), and that cast is now provably safe.
 */
