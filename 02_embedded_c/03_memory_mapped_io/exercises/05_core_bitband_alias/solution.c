/*
 * Solution 05 - Bit-band alias addresses
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

#define REGION_SIZE 0x00100000u /* 1 MB bit-band region */
#define ALIAS_SIZE 0x02000000u  /* 32 MB alias region */

static const uint32_t kRegion[2] = {0x20000000u, 0x40000000u};
static const uint32_t kAlias[2] = {0x22000000u, 0x42000000u};

bool bitband_alias(uint32_t word_addr, unsigned bit, uint32_t *alias) {
    if ((word_addr & 3u) != 0u || bit > 31u) {
        return false;
    }
    for (int r = 0; r < 2; r++) {
        if (word_addr - kRegion[r] < REGION_SIZE) {
            uint32_t byte_offset = word_addr - kRegion[r] + bit / 8u;
            *alias = kAlias[r] + byte_offset * 32u + (bit % 8u) * 4u;
            return true;
        }
    }
    return false;
}

bool bitband_target(uint32_t alias, uint32_t *word_addr, unsigned *bit) {
    if ((alias & 3u) != 0u) {
        return false;
    }
    for (int r = 0; r < 2; r++) {
        if (alias - kAlias[r] < ALIAS_SIZE) {
            uint32_t offset = alias - kAlias[r];
            uint32_t byte_offset = offset / 32u;
            unsigned bit_in_byte = (unsigned)((offset % 32u) / 4u);
            *word_addr = kRegion[r] + (byte_offset & ~3u);
            *bit = (unsigned)((byte_offset & 3u) * 8u) + bit_in_byte;
            return true;
        }
    }
    return false;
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
