/*
 * Solution 06 - Build a lookup table once, on first use
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

static uint8_t s_table[256];
static bool s_built;
static uint32_t s_builds;

const uint8_t *crc8_table(void) {
    if (!s_built) {
        for (uint32_t i = 0; i < 256u; i++) {
            uint8_t crc = (uint8_t)i;
            for (int bit = 0; bit < 8; bit++) {
                if ((crc & 0x80u) != 0u) {
                    crc = (uint8_t)((unsigned)(crc << 1) ^ 0x07u);
                } else {
                    crc = (uint8_t)(crc << 1);
                }
            }
            s_table[i] = crc;
        }
        s_built = true;
        s_builds++;
    }
    return s_table;
}

uint32_t crc8_table_builds(void) { return s_builds; }

uint8_t crc8(const uint8_t *data, size_t len) {
    const uint8_t *t = crc8_table();
    uint8_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc = t[crc ^ data[i]];
    }
    return crc;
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

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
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

/* Bitwise reference implementation. */
static uint8_t crc8_bitwise(const uint8_t *d, size_t n) {
    uint8_t crc = 0;
    for (size_t i = 0; i < n; i++) {
        crc ^= d[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x80u) {
                crc = (uint8_t)((unsigned)(crc << 1) ^ 0x07u);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void test_check_value(void) {
    const uint8_t msg[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    check_eq((uintmax_t)crc8(msg, sizeof msg), 0xF4, __LINE__);
    check_eq((uintmax_t)crc8(msg, 0), 0x00, __LINE__);
}

static void test_table_built_once_same_pointer(void) {
    const uint8_t *a = crc8_table();
    const uint8_t *b = crc8_table();
    if (!check(a != NULL, __LINE__)) return;
    check_ptr(a, b, __LINE__);
    check_eq((uintmax_t)a[1], 0x07, __LINE__);
    check_eq((uintmax_t)a[0x80], 0x89, __LINE__);
    const uint8_t x[3] = {1, 2, 3};
    (void)crc8(x, 3);
    check_eq((uintmax_t)crc8_table_builds(), 1, __LINE__);
}

static void test_matches_bitwise_reference(void) {
    uint8_t buf[64];
    for (size_t i = 0; i < sizeof buf; i++) {
        buf[i] = (uint8_t)(i * 37u + 11u);
    }
    for (size_t n = 0; n <= sizeof buf; n++) {
        check_eq((uintmax_t)crc8(buf, n), (uintmax_t)crc8_bitwise(buf, n), __LINE__);
    }
}

static void test_appending_crc_gives_zero(void) {
    uint8_t frame[4] = {0x01, 0x23, 0x45, 0};
    frame[3] = crc8(frame, 3);
    check_eq((uintmax_t)crc8(frame, 4), 0, __LINE__); /* how a receiver validates a frame */
}

int main(void) {
    run("check value", test_check_value);
    run("table built once same pointer", test_table_built_once_same_pointer);
    run("matches bitwise reference", test_matches_bitwise_reference);
    run("appending crc gives zero", test_appending_crc_gives_zero);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
