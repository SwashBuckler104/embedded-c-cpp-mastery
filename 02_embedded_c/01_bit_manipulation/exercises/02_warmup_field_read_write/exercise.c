/*
 * Exercise 02 - warm-up (10 min) - Read and write a register field
 *
 * Peripheral registers pack several fields into one word: a 4-bit prescaler, a 2-bit mode, a
 * 1-bit enable. Write the read-modify-write helpers.
 *
 *     // Field of width bits starting at bit offset. 1 <= width <= 32, offset + width <= 32.
 *     uint32_t field_read(uint32_t reg, unsigned offset, unsigned width);
 *     // Returns reg with that field replaced by value (extra high bits of value are ignored).
 *     uint32_t field_write(uint32_t reg, unsigned offset, unsigned width, uint32_t value);
 *
 * RULES
 *   - width == 32 (the whole register) must work. (1u << 32) - 1 is UB.
 *   - Bits outside the field are never changed.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint32_t field_read(uint32_t reg, unsigned offset, unsigned width) {
    (void)reg;
    (void)offset;
    (void)width;
    return 0; /* TODO */
}

uint32_t field_write(uint32_t reg, unsigned offset, unsigned width, uint32_t value) {
    (void)offset;
    (void)width;
    (void)value;
    return reg; /* TODO */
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_read_fields(void) {
    const uint32_t reg = 0xDEADBEEFu;
    check_eq((uintmax_t)field_read(reg, 0, 4), 0xFu, __LINE__);
    check_eq((uintmax_t)field_read(reg, 4, 8), 0xEEu, __LINE__);
    check_eq((uintmax_t)field_read(reg, 28, 4), 0xDu, __LINE__);
    check_eq((uintmax_t)field_read(reg, 31, 1), 1u, __LINE__);
    check_eq((uintmax_t)field_read(reg, 0, 32), 0xDEADBEEFu, __LINE__);
}

static void test_write_keeps_neighbours(void) {
    check_eq((uintmax_t)field_write(0xFFFFFFFFu, 8, 4, 0x0u), 0xFFFFF0FFu, __LINE__);
    check_eq((uintmax_t)field_write(0x00000000u, 8, 4, 0xAu), 0x00000A00u, __LINE__);
    check_eq((uintmax_t)field_write(0x12345678u, 0, 32, 0xCAFEF00Du), 0xCAFEF00Du, __LINE__);
    check_eq((uintmax_t)field_write(0x00000000u, 31, 1, 1u), 0x80000000u, __LINE__);
}

static void test_write_ignores_oversized_value(void) {
    /* 0x1F does not fit a 4-bit field: only 0xF may land, bit 4 must not spill. */
    check_eq((uintmax_t)field_write(0x00000000u, 4, 4, 0x1Fu), 0x000000F0u, __LINE__);
}

static void test_round_trip_all_positions(void) {
    for (unsigned w = 1; w <= 32; w++) {
        for (unsigned off = 0; off + w <= 32; off++) {
            const uint32_t v = 0x5A5A5A5Au & (0xFFFFFFFFu >> (32u - w));
            const uint32_t r = field_write(0xC3C3C3C3u, off, w, v);
            if (field_read(r, off, w) != v) {
                check_eq((uintmax_t)field_read(r, off, w), (uintmax_t)v, __LINE__);
                return;
            }
        }
    }
}

int main(void) {
    run("read fields", test_read_fields);
    run("write keeps neighbours", test_write_keeps_neighbours);
    run("write ignores oversized value", test_write_ignores_oversized_value);
    run("round trip all positions", test_round_trip_all_positions);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Build the mask from all-ones shifted right: 0xFFFFFFFFu >> (32 - width) has width low bits
 *    set, for every width from 1 to 32.
 *
 * 2. Read: (reg >> offset) & low_mask. Write: (reg & ~(low_mask << offset)) | ((value & low_mask)
 *    << offset).
 *
 * 3. Mask value before shifting. Otherwise its extra bits can spill into neighbouring fields.
 */
