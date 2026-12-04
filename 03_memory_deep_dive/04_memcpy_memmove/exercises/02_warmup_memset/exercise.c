/*
 * Exercise 02 - warm-up (5-10 min) - `memset`
 *
 *     // fills n bytes with (unsigned char)c; returns dst
 *     void *my_memset(void *dst, int c, size_t n);
 *
 * RULES
 *   - c is an int, but only its low 8 bits are used: my_memset(p, 0x1FF, n) fills with 0xFF.
 *   - Byte loop first. Optional stretch: fill whole words after an alignment prologue, by
 *     building a word of repeated bytes (0x0101010101010101 * (unsigned char)c).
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

void *my_memset(void *dst, int c, size_t n) {
    (void)c;
    (void)n;
    return dst; /* TODO */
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

static void test_fills_exact_range(void) {
    for (size_t n = 0; n <= 70; n++) {
        unsigned char b[80];
        memset(b, 0x11, sizeof b);
        check_ptr(my_memset(b + 1, 0xA5, n), b + 1, __LINE__);
        for (size_t i = 0; i < n; i++) {
            if (b[1 + i] != 0xA5) {
                check_eq((uintmax_t)b[1 + i], 0xA5, __LINE__);
                return;
            }
        }
        check_eq((uintmax_t)b[0], 0x11, __LINE__);
        check_eq((uintmax_t)b[1 + n], 0x11, __LINE__);
    }
}

static void test_only_low_byte_of_c(void) {
    unsigned char b[4];
    my_memset(b, 0x1FF, sizeof b);
    check_eq((uintmax_t)b[3], 0xFF, __LINE__);
    my_memset(b, -1, sizeof b);
    check_eq((uintmax_t)b[0], 0xFF, __LINE__);
}

static void test_int_array_gets_byte_pattern(void) {
    uint32_t w[2];
    my_memset(w, 1, sizeof w);
    check_eq((uintmax_t)w[0], 0x01010101u, __LINE__);
}

int main(void) {
    run("fills exact range", test_fills_exact_range);
    run("only low byte of c", test_only_low_byte_of_c);
    run("int array gets byte pattern", test_int_array_gets_byte_pattern);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Convert once: const unsigned char v = (unsigned char)c;.
 *
 * 2. Why does memset(p, 1, n) on an int array not set each int to 1? (Every byte becomes 1, so
 *    each int becomes 0x01010101.)
 *
 * 3. Compilers may delete a memset of a buffer that is never read again. To wipe secrets, use
 *    memset_explicit (C23), explicit_bzero, or a volatile-pointer loop.
 */
