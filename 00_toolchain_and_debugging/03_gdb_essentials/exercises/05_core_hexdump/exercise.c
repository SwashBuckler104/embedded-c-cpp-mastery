/*
 * Exercise 05 - core (20-30 min) - A hexdump line formatter
 *
 * When there's no debugger (a field unit, a production line, a bootloader), firmware dumps
 * memory over a UART in the familiar xxd / GDB x/16xb layout. Write the formatter for one line:
 *
 *     // Format up to 16 bytes from data, labelled with address addr, into out:
 *     //   "20001000: 48 65 6c 6c 6f 00 ff 7e 0a 01 02 03 04 05 06 07  |Hello..~........|"
 *     // Returns the string length (excluding '\0'), or 0 if out is too small or n > 16.
 *     size_t hexdump_line(const uint8_t *data, size_t n, uint32_t addr, char *out, size_t cap);
 *
 * FORMAT, EXACTLY
 *   - 8 lower-case hex digits of the address, then ": ".
 *   - For each of the 16 byte positions: two lower-case hex digits and a space. Positions past n
 *     are three spaces, so the ASCII column always starts at the same place.
 *   - One more space, then |, then one character per byte present (0x20..0x7e as itself, anything
 *     else as .), then |.
 *   - A full line is therefore 8 + 2 + 16*3 + 1 + 1 + 16 + 1 = 77 characters. A line with n bytes
 *     has 61 + n characters.
 *
 * RULES
 *   - No printf-family functions (a bootloader often doesn't link them): write the hex digits
 *     yourself.
 *   - Never write past out[cap - 1]. Check the size first.
 *
 *   Expected complexity: O(16).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

size_t hexdump_line(const uint8_t *data, size_t n, uint32_t addr, char *out, size_t cap) {
    /* TODO */
    (void)data;
    (void)n;
    (void)addr;
    (void)out;
    (void)cap;
    return 0;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. static const char hex[] = "0123456789abcdef";, then hex[b >> 4] and hex[b & 0xF].
 *
 * 2. Compute the length up front (61 + n) and return 0 if cap < len + 1. After that, you can write
 *    without further checks.
 *
 * 3. Address digits: shift right by 28, 24, ..., 0 and mask with 0xF.
 */
