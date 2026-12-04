/*
 * Solution 06 - A crash record that survives reset
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t magic;
    uint32_t pc;
    uint32_t lr;
    uint32_t cfsr;
    uint32_t reset_count;
    uint32_t check;
} crash_record_t;
#define CRASH_MAGIC 0xDEADC0DEu

/* ===================== SOLUTION ===================== */

/* XOR of every field with a constant: any single-bit flip changes it, and
 * all-zero / all-one RAM can't produce a matching (magic, check) pair. */
static uint32_t compute_check(const crash_record_t *r) {
    return 0x5A5AA5A5u ^ r->magic ^ r->pc ^ r->lr ^ r->cfsr ^ r->reset_count;
}

bool crash_record_valid(const crash_record_t *r) {
    return r->magic == CRASH_MAGIC && r->check == compute_check(r);
}

void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr) {
    const uint32_t previous = crash_record_valid(r) ? r->reset_count : 0u;
    r->magic = CRASH_MAGIC;
    r->pc = pc;
    r->lr = lr;
    r->cfsr = cfsr;
    r->reset_count = previous + 1u;
    r->check = compute_check(r);
}

void crash_record_clear(crash_record_t *r) {
    r->magic = 0u;
    r->check = 0u;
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

static void fill(crash_record_t *r, uint32_t word) {
    uint32_t *w = (uint32_t *)r; /* the struct is six uint32_t members */
    for (size_t i = 0; i < sizeof *r / 4u; i++) {
        w[i] = word;
    }
}

static void test_power_on_garbage_is_invalid(void) {
    crash_record_t r;
    fill(&r, 0x00000000u);
    check(!crash_record_valid(&r), __LINE__);
    fill(&r, 0xFFFFFFFFu);
    check(!crash_record_valid(&r), __LINE__);
    uint32_t seed = 1u;
    for (int i = 0; i < 1000; i++) {
        uint32_t *w = (uint32_t *)&r;
        for (size_t k = 0; k < 6; k++) {
            seed = seed * 1103515245u + 12345u;
            w[k] = seed;
        }
        check(!crash_record_valid(&r), __LINE__);
    }
    fill(&r, 0x12345678u);
    r.magic = CRASH_MAGIC; /* magic alone must not be enough */
    check(!crash_record_valid(&r), __LINE__);
}

static void test_save_then_valid_and_counting(void) {
    crash_record_t r;
    fill(&r, 0xA5A5A5A5u); /* garbage from power-on */
    crash_record_save(&r, 0x08001234u, 0x08000F01u, 0x00000400u);
    check(crash_record_valid(&r), __LINE__);
    check_eq((uintmax_t)r.reset_count, 1, __LINE__);
    check_eq((uintmax_t)r.pc, 0x08001234u, __LINE__);
    crash_record_save(&r, 0x08005678u, 0x0u, 0x0u);
    check_eq((uintmax_t)r.reset_count, 2, __LINE__);
    check(crash_record_valid(&r), __LINE__);
    crash_record_clear(&r);
    check(!crash_record_valid(&r), __LINE__);
    crash_record_save(&r, 1u, 2u, 3u);
    check_eq((uintmax_t)r.reset_count, 1, __LINE__);
}

static void test_every_single_bit_flip_detected(void) {
    crash_record_t r;
    memset(&r, 0, sizeof r);
    crash_record_save(&r, 0x08001234u, 0x08000F01u, 0x00008200u);
    uint8_t *bytes = (uint8_t *)&r;
    for (size_t i = 0; i < sizeof r; i++) {
        for (unsigned b = 0; b < 8; b++) {
            bytes[i] ^= (uint8_t)(1u << b);
            if (crash_record_valid(&r)) {
                check(0 && "a single-bit flip was not detected", __LINE__);
                return;
            }
            bytes[i] ^= (uint8_t)(1u << b);
        }
    }
    check(crash_record_valid(&r), __LINE__);
}

int main(void) {
    run("power on garbage is invalid", test_power_on_garbage_is_invalid);
    run("save then valid and counting", test_save_then_valid_and_counting);
    run("every single bit flip detected", test_every_single_bit_flip_detected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
