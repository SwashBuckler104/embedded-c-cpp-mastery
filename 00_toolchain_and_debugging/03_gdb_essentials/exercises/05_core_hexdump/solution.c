/*
 * Solution 05 - A hexdump line formatter
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

size_t hexdump_line(const uint8_t *data, size_t n, uint32_t addr, char *out, size_t cap) {
    static const char hex[] = "0123456789abcdef";
    if (n > 16u) {
        return 0;
    }
    size_t len = 61u + n;
    if (cap < len + 1u) {
        return 0;
    }
    char *p = out;
    for (int shift = 28; shift >= 0; shift -= 4) {
        *p++ = hex[(addr >> shift) & 0xFu];
    }
    *p++ = ':';
    *p++ = ' ';
    for (size_t i = 0; i < 16u; i++) {
        if (i < n) {
            *p++ = hex[data[i] >> 4];
            *p++ = hex[data[i] & 0xFu];
        } else {
            *p++ = ' ';
            *p++ = ' ';
        }
        *p++ = ' ';
    }
    *p++ = ' ';
    *p++ = '|';
    for (size_t i = 0; i < n; i++) {
        *p++ = (data[i] >= 0x20u && data[i] <= 0x7Eu) ? (char)data[i] : '.';
    }
    *p++ = '|';
    *p = '\0';
    return len;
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

static void test_full_line(void) {
    const uint8_t d[16] = {'H', 'e', 'l', 'l', 'o', 0x00, 0xFF, 0x7E,
                           0x0A, 1, 2, 3, 4, 5, 6, 7};
    char out[100];
    check_eq((uintmax_t)hexdump_line(d, 16, 0x20001000u, out, sizeof out), 77, __LINE__);
    check_str(out,
              "20001000: 48 65 6c 6c 6f 00 ff 7e 0a 01 02 03 04 05 06 07  |Hello..~........|",
              __LINE__);
}

static void test_short_line_keeps_ascii_column_aligned(void) {
    const uint8_t d[3] = {'A', ' ', 0x80};
    char out[100];
    check_eq((uintmax_t)hexdump_line(d, 3, 0xDEADBEEFu, out, sizeof out), 64, __LINE__);
    check_str(out, "deadbeef: 41 20 80                                         |A .|", __LINE__);
    check_eq((uintmax_t)hexdump_line(d, 0, 0, out, sizeof out), 61, __LINE__);
    check_str(out, "00000000:                                                  ||", __LINE__);
}

static void test_exact_capacity_and_too_small(void) {
    const uint8_t d[16] = {0};
    char *out = malloc(78); /* exact: 77 characters + '\0' (ASan checks the bound) */
    if (!check(out != NULL, __LINE__)) return;
    check_eq((uintmax_t)hexdump_line(d, 16, 0, out, 78), 77, __LINE__);
    check_eq((uintmax_t)strlen(out), 77, __LINE__);
    memset(out, 'Z', 78);
    check_eq((uintmax_t)hexdump_line(d, 16, 0, out, 77), 0, __LINE__);
    check_eq((uintmax_t)out[0], 'Z', __LINE__); /* nothing written when it doesn't fit */
    check_eq((uintmax_t)hexdump_line(d, 17, 0, out, 78), 0, __LINE__);
    free(out);
}

int main(void) {
    run("full line", test_full_line);
    run("short line keeps ascii column aligned", test_short_line_keeps_ascii_column_aligned);
    run("exact capacity and too small", test_exact_capacity_and_too_small);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
