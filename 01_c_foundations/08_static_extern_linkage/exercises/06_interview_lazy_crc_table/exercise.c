/*
 * Exercise 06 - interview (20-30 min) - Build a lookup table once, on first use
 *
 * Table-driven CRC-8 (polynomial 0x07, initial value 0x00, no reflection, the variant SMBus PEC
 * uses) needs a 256-byte table. Build it lazily: the first call to crc8_table() computes it,
 * and every later call returns the same pointer without recomputing.
 *
 *     const uint8_t *crc8_table(void);          // same pointer every call; built once
 *     uint32_t crc8_table_builds(void);         // how many times the table was computed
 *     uint8_t crc8(const uint8_t *data, size_t len);   // uses the table
 *
 * Check value: crc8("123456789", 9) == 0xF4.
 *
 * RULES
 *   - Table and "built" flag are static (no heap, no exported globals).
 *   - The table entry for byte i: start with crc = i, then 8 times: if the top bit is set, crc =
 *     (crc << 1) ^ 0x07, else crc <<= 1 (keeping 8 bits).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

const uint8_t *crc8_table(void) {
    return NULL; /* TODO */
}

uint32_t crc8_table_builds(void) {
    return 0; /* TODO */
}

uint8_t crc8(const uint8_t *data, size_t len) {
    (void)data;
    (void)len;
    return 0; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Two statics inside crc8_table: the array and a bool built. Or put them at file scope so
 *    crc8_table_builds can see the counter.
 *
 * 2. Table-driven step: crc = table[crc ^ byte].
 *
 * 3. Cast after every shift: (uint8_t)(crc << 1). Otherwise integer promotion keeps the 9th bit
 *    and -Wconversion complains. Use if/else rather than ?: with two uint8_t arms: the conditional
 *    operator promotes both arms to int, so the assignment is narrowing again.
 *
 * FOLLOW-UP QUESTIONS
 *   - Is this thread-safe? What happens if two RTOS tasks call it at the same time on first use?
 *     (In C you'd use call_once, a mutex, or build it in init code before the scheduler starts.
 *     In C++, a function-local static has thread-safe initialisation, unless the toolchain uses
 *     -fno-threadsafe-statics, which is common on MCUs.)
 *   - Why might you prefer a const table generated at build time? (It sits in flash, costs no RAM
 *     and no start-up time, and can't be corrupted. In C++ a constexpr function can generate it.)
 *   - Trade-offs between table-driven, nibble-table (16 entries) and bitwise CRC on a small MCU.
 */
