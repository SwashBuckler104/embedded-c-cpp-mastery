/*
 * Solution 06 - Find the bug: one byte too far
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

/* ===================== SOLUTION ===================== */

int to_hex(const uint8_t *in, size_t n, char *out, size_t cap) {
    static const char kDigits[] = "0123456789ABCDEF";
    if (cap < 2u * n + 1u) { /* two characters per byte, plus the terminator */
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        out[2u * i] = kDigits[in[i] >> 4];
        out[2u * i + 1u] = kDigits[in[i] & 0x0Fu];
    }
    out[2u * n] = '\0';
    return (int)(2u * n);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

/* ---- guarded buffers: exact-size under ASan (it reports any overrun), otherwise followed by
 * guard bytes that the checks test ---- */
#define GUARD_LEN 32u
#define GUARD_BYTE 0xA5u

static uint8_t *guarded_alloc(size_t n) {
#ifdef HAVE_ASAN
    return malloc(n == 0u ? 1u : n);
#else
    uint8_t *p = malloc(n + GUARD_LEN);
    if (p != NULL) {
        memset(p + n, GUARD_BYTE, GUARD_LEN);
    }
    return p;
#endif
}

static int guard_intact(const uint8_t *p, size_t n) {
#ifdef HAVE_ASAN
    (void)p;
    (void)n;
    return 1; /* an overrun would already have stopped the checks with a report */
#else
    for (size_t i = 0; i < GUARD_LEN; i++) {
        if (p[n + i] != GUARD_BYTE) {
            return 0;
        }
    }
    return 1;
#endif
}
/* ---- end of guarded buffers ---- */

static const uint8_t kFrame[4] = {0x0A, 0x1B, 0xFF, 0x00};

static void test_fits_exactly(void) {
    uint8_t *buf = guarded_alloc(9);
    if (!check(buf != NULL, __LINE__)) return;
    check_eq((uintmax_t)to_hex(kFrame, 4, (char *)buf, 9), 8, __LINE__);
    check_str((char *)buf, "0A1BFF00", __LINE__);
    check(guard_intact(buf, 9), __LINE__);
    free(buf);
}

static void test_one_byte_short_is_refused(void) {
    uint8_t *buf = guarded_alloc(8);
    if (!check(buf != NULL, __LINE__)) return;
    check_eq((uintmax_t)to_hex(kFrame, 4, (char *)buf, 8), (uintmax_t)(-1), __LINE__);
    check(guard_intact(buf, 8), __LINE__);
    free(buf);
}

static void test_empty_input(void) {
    uint8_t *buf = guarded_alloc(1);
    if (!check(buf != NULL, __LINE__)) return;
    check_eq((uintmax_t)to_hex(kFrame, 0, (char *)buf, 1), 0, __LINE__);
    check_str((char *)buf, "", __LINE__);
    check(guard_intact(buf, 1), __LINE__);
    check_eq((uintmax_t)to_hex(kFrame, 0, (char *)buf, 0), (uintmax_t)(-1), __LINE__);
    check(guard_intact(buf, 1), __LINE__);
    free(buf);
}

int main(void) {
    run("fits exactly", test_fits_exactly);
    run("one byte short is refused", test_one_byte_short_is_refused);
    run("empty input", test_empty_input);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
