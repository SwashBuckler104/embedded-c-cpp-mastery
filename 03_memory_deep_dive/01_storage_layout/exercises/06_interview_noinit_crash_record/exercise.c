/*
 * Exercise 06 - interview (25-30 min) - A crash record that survives reset
 *
 * When a deployed device faults, the HardFault handler can't print anything. A common pattern
 * is to save a small crash record into RAM that the startup code doesn't initialise (a .noinit
 * section), trigger a software reset, and on the next boot report and clear the record.
 *
 * The catch: after a power-on reset, that RAM holds random garbage, so the firmware must be
 * able to tell a genuine record from noise.
 *
 *     typedef struct {
 *         uint32_t magic;        // CRASH_MAGIC when valid
 *         uint32_t pc;           // faulting instruction address (from the stacked frame)
 *         uint32_t lr;
 *         uint32_t cfsr;         // Configurable Fault Status Register snapshot
 *         uint32_t reset_count;  // consecutive crash resets, 1 for the first
 *         uint32_t check;        // integrity word, computed by you
 *     } crash_record_t;
 *     #define CRASH_MAGIC 0xDEADC0DEu
 *
 *     // Called from the fault handler. If r already holds a valid record, increment its
 *     // reset_count; otherwise start at 1.
 *     void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr);
 *     // True only for a record written by crash_record_save and not corrupted since.
 *     bool crash_record_valid(const crash_record_t *r);
 *     // Invalidate (after reporting).
 *     void crash_record_clear(crash_record_t *r);
 *
 * RULES
 *   - crash_record_valid must reject: all-zero RAM, all-ones RAM, random patterns, a correct
 *     magic with garbage elsewhere, and any single-bit flip in a valid record.
 *   - No heap, no library calls in save: it runs in a fault handler with a possibly corrupted
 *     system.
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

/* ===================== YOUR CODE ===================== */

void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr) {
    r->magic = CRASH_MAGIC; /* TODO: everything else */
    (void)pc;
    (void)lr;
    (void)cfsr;
}

bool crash_record_valid(const crash_record_t *r) {
    return r->magic == CRASH_MAGIC; /* TODO: not enough */
}

void crash_record_clear(crash_record_t *r) {
    (void)r; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. A magic number alone is weak: a record with magic set but stale other fields passes. Protect
 *    all fields with a check word.
 *
 * 2. Any function of the other five fields that changes when one bit changes will do. XOR of all
 *    fields with a constant catches every single-bit flip. A CRC-32 is stronger against multi-bit
 *    errors.
 *
 * 3. Validate before incrementing reset_count, and recompute the check after updating the fields.
 *
 * FOLLOW-UP QUESTIONS
 *   - How do you place the record in .noinit (__attribute__((section(".noinit"))) plus a NOLOAD
 *     output section in the linker script; see ../../arm/cortex_m4.ld)?
 *   - How does the bootloader avoid zeroing it, and what about a watchdog reset?
 *   - How would you recover the faulting PC on Cortex-M (MSP or PSP from EXC_RETURN bit 2, then
 *     the stacked frame at offset 24)?
 *   - What should the firmware do after N consecutive crash resets (safe mode, roll back the
 *     image)?
 */
