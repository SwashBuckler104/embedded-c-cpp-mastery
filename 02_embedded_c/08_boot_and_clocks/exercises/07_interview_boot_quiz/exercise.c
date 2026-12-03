/*
 * Exercise 07 - interview (10 min) - Quiz: boot, clocks and bootloaders
 *
 * True or false?
 *
 *   #   Statement
 *   1   On a Cortex-M, the hardware loads the initial stack pointer from the first word of the
 *       vector table at reset.
 *   2   The reset handler's address in the vector table must have bit 0 set.
 *   3   Most Cortex-M microcontrollers start from an internal RC oscillator after reset, and
 *       software must start the crystal and the PLL.
 *   4   When raising the core clock, switch to the faster clock first, then increase the flash
 *       wait states.
 *   5   Global variables with initialisers already hold their values when the reset handler starts.
 *   6   On bare metal, functions marked __attribute__((destructor)) usually never run.
 *   7   A bootloader can start an application by calling its reset handler like a function;
 *       VTOR and the stack pointer don't matter.
 *   8   On a Cortex-M4, the vector table address in VTOR must be aligned to the table size
 *       rounded up to a power of two, and at least 128 bytes.
 *   9   On an STM32F4, a timer on an APB bus divided by 4 runs at twice that bus's clock.
 *   10  Reading the reset-cause flags at boot without clearing them can make later resets look
 *       like the earlier cause.
 *   11  The FPU must be enabled (CPACR) before any code that may execute floating-point
 *       instructions, which can include compiler-generated code in the startup path.
 *   12  If the external crystal never starts, the hardware detects it and resets the chip
 *       automatically, so start-up code can wait for the ready flag without a timeout.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: On a Cortex-M, the hardware loads the initial stack pointer from the first
            word of the vector table at reset. */
    "?", /*  2: The reset handler's address in the vector table must have bit 0 set. */
    "?", /*  3: Most Cortex-M microcontrollers start from an internal RC oscillator after
            reset, and software must start the crystal and the PLL. */
    "?", /*  4: When raising the core clock, switch to the faster clock first, then increase
            the flash wait states. */
    "?", /*  5: Global variables with initialisers already hold their values when the reset
            handler starts. */
    "?", /*  6: On bare metal, functions marked __attribute__((destructor)) usually never
            run. */
    "?", /*  7: A bootloader can start an application by calling its reset handler like a
            function; VTOR and the stack pointer don't matter. */
    "?", /*  8: On a Cortex-M4, the vector table address in VTOR must be aligned to the table
            size rounded up to a power of two, and at least 128 bytes. */
    "?", /*  9: On an STM32F4, a timer on an APB bus divided by 4 runs at twice that bus's
            clock. */
    "?", /* 10: Reading the reset-cause flags at boot without clearing them can make later
            resets look like the earlier cause. */
    "?", /* 11: The FPU must be enabled (CPACR) before any code that may execute floating-
            point instructions, which can include compiler-generated code in the startup
            path. */
    "?", /* 12: If the external crystal never starts, the hardware detects it and resets the
            chip automatically, so start-up code can wait for the ready flag without a
            timeout. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_boot_quiz(void) { check_answers(); }

int main(void) {
    test_boot_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The order of a clock change: exercise 01. The checks and steps before a jump: exercise 04.
 *
 * 2. A clock security system, where present, has to be enabled, and it watches a crystal that has
 *    already started. A crystal that never starts just leaves its ready flag clear.
 */
