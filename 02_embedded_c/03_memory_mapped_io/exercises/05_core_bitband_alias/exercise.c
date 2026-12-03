/*
 * Exercise 05 - core (20 min) - Bit-band alias addresses
 *
 * Cortex-M3 and M4 map every bit of two 1 MB regions to its own 32-bit word in an alias region.
 * Writing 0 or 1 to the alias word clears or sets that one bit atomically, with no
 * read-modify-write visible to software and no interrupt masking.
 *
 *      bit-band region                       alias region
 *      SRAM        0x20000000..0x200FFFFF -> 0x22000000..0x23FFFFFF
 *      peripheral  0x40000000..0x400FFFFF -> 0x42000000..0x43FFFFFF
 *      alias = alias_base + byte_offset * 32 + bit * 4
 *
 *     // Alias word address for bit bit (0-31) of the 32-bit word at word_addr.
 *     // Returns false if word_addr isn't 4-byte aligned, the bit is out of range, or
 *     // the word isn't in one of the two bit-band regions.
 *     bool bitband_alias(uint32_t word_addr, unsigned bit, uint32_t *alias);
 *
 *     // The reverse: from an alias address back to the word address and bit number.
 *     // Returns false for addresses outside the alias regions or not 4-byte aligned.
 *     bool bitband_target(uint32_t alias, uint32_t *word_addr, unsigned *bit);
 *
 * Note that the formula uses the byte offset. Bit n of the word at A lives in byte A + n / 8,
 * at bit n % 8 of that byte.
 *
 * Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

bool bitband_alias(uint32_t word_addr, unsigned bit, uint32_t *alias) {
    /* TODO */
    (void)word_addr;
    (void)bit;
    (void)alias;
    return false;
}

bool bitband_target(uint32_t alias, uint32_t *word_addr, unsigned *bit) {
    /* TODO */
    (void)alias;
    (void)word_addr;
    (void)bit;
    return false;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_known_aliases(void) {
    uint32_t a = 0;
    check(bitband_alias(0x20000300u, 2, &a), __LINE__);
    check_eq((uintmax_t)a, 0x22006008u, __LINE__);
    check(bitband_alias(0x40020014u, 5, &a), __LINE__); /* GPIOA ODR bit 5 on an STM32F4 */
    check_eq((uintmax_t)a, 0x42400294u, __LINE__);
    check(bitband_alias(0x20000000u, 15, &a), __LINE__); /* byte 1, bit 7 */
    check_eq((uintmax_t)a, 0x2200003Cu, __LINE__);
    check(bitband_alias(0x200FFFFCu, 31, &a), __LINE__); /* the very last bit of SRAM's region */
    check_eq((uintmax_t)a, 0x23FFFFFCu, __LINE__);
}

static void test_rejects_bad_inputs(void) {
    uint32_t a = 0x12345678u;
    check(!bitband_alias(0x20000002u, 0, &a), __LINE__);  /* unaligned */
    check(!bitband_alias(0x20000000u, 32, &a), __LINE__); /* bit out of range */
    check(!bitband_alias(0x20100000u, 0, &a), __LINE__);  /* just past the region */
    check(!bitband_alias(0x08000000u, 0, &a), __LINE__);  /* flash: no bit-banding */
    check(!bitband_alias(0x1FFFFFFCu, 0, &a), __LINE__);  /* just below */
    check_eq((uintmax_t)a, 0x12345678u, __LINE__);
}

static void test_round_trip(void) {
    const uint32_t words[] = {0x20000000u, 0x20000300u, 0x2001FFF0u, 0x40000000u, 0x40021018u};
    for (unsigned w = 0; w < 5; w++) {
        for (unsigned b = 0; b < 32; b++) {
            uint32_t alias = 0, back = 0;
            unsigned bit = 99;
            if (!check(bitband_alias(words[w], b, &alias), __LINE__)) return;
            if (!check(bitband_target(alias, &back, &bit), __LINE__)) return;
            check_eq((uintmax_t)back, (uintmax_t)words[w], __LINE__);
            check_eq((uintmax_t)bit, (uintmax_t)b, __LINE__);
        }
    }
    uint32_t wa;
    unsigned bit;
    check(!bitband_target(0x24000000u, &wa, &bit), __LINE__);
    check(!bitband_target(0x22000002u, &wa, &bit), __LINE__);
    check(!bitband_target(0x20000000u, &wa, &bit), __LINE__);
}

int main(void) {
    run("known aliases", test_known_aliases);
    run("rejects bad inputs", test_rejects_bad_inputs);
    run("round trip", test_round_trip);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Turn (word address, bit 0-31) into (byte address, bit 0-7) first: byte = word_addr + bit / 8,
 *    bit_in_byte = bit % 8. Then apply the formula with byte - region_base.
 *
 * 2. For the reverse: offset = alias - alias_base, byte_offset = offset / 32, bit_in_byte =
 *    (offset % 32) / 4. Then convert back to a word address and a 0-31 bit number.
 *
 * 3. Region checks: addr - 0x20000000u < 0x00100000u (unsigned arithmetic makes this a single
 *    comparison).
 */
