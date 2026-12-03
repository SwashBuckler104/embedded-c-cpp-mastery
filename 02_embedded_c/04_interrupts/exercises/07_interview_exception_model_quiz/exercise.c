/*
 * Exercise 07 - interview (10 min) - Quiz: the Cortex-M exception model
 *
 * True or false, for Cortex-M3/M4 (ARMv7-M)?
 *
 *   #   Statement
 *   1   With zero-wait-state memory, interrupt entry takes about 12 clock cycles.
 *   2   Tail-chaining lets the core go straight from one ISR to the next pending one without
 *       unstacking and re-stacking the registers.
 *   3   If a more urgent interrupt arrives while a less urgent one is still being stacked, the
 *       core can service the more urgent one first without stacking twice (late arrival).
 *   4   An ISR must be declared with a special compiler keyword (such as __interrupt) because
 *       it needs a special return instruction.
 *   5   Two interrupts with the same preemption priority can nest.
 *   6   Setting PRIMASK masks NMI and HardFault too.
 *   7   BASEPRI = 0 masks all configurable interrupts.
 *   8   Priority value 0 is the most urgent configurable priority.
 *   9   With lazy FP stacking, the core reserves space for the FP registers but only saves them
 *       if the ISR actually uses the FPU.
 *   10  Clearing a level-sensitive interrupt's pending bit in the NVIC, without clearing the
 *       peripheral's flag, stops it from re-triggering.
 *   11  Writing a 1 to a bit of NVIC_ICER disables that interrupt without a read-modify-write.
 *   12  If thread mode uses the process stack (PSP), the hardware pushes the exception frame
 *       onto the PSP, and the handler itself then runs on the MSP.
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
    "?", /*  1: With zero-wait-state memory, interrupt entry takes about 12 clock cycles. */
    "?", /*  2: Tail-chaining lets the core go straight from one ISR to the next pending one
            without unstacking and re-stacking the registers. */
    "?", /*  3: If a more urgent interrupt arrives while a less urgent one is still being
            stacked, the core can service the more urgent one first without stacking twice
            (late arrival). */
    "?", /*  4: An ISR must be declared with a special compiler keyword (such as __interrupt)
            because it needs a special return instruction. */
    "?", /*  5: Two interrupts with the same preemption priority can nest. */
    "?", /*  6: Setting PRIMASK masks NMI and HardFault too. */
    "?", /*  7: BASEPRI = 0 masks all configurable interrupts. */
    "?", /*  8: Priority value 0 is the most urgent configurable priority. */
    "?", /*  9: With lazy FP stacking, the core reserves space for the FP registers but only
            saves them if the ISR actually uses the FPU. */
    "?", /* 10: Clearing a level-sensitive interrupt's pending bit in the NVIC, without
            clearing the peripheral's flag, stops it from re-triggering. */
    "?", /* 11: Writing a 1 to a bit of NVIC_ICER disables that interrupt without a read-
            modify-write. */
    "?", /* 12: If thread mode uses the process stack (PSP), the hardware pushes the
            exception frame onto the PSP, and the handler itself then runs on the MSP. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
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

static void test_exception_model_quiz(void) { check_answers(); }

int main(void) {
    test_exception_model_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The hardware saves r0-r3, r12, lr, pc and xPSR, so an AAPCS-compliant C function is a valid
 *    handler, and the return is a normal bx lr with a magic EXC_RETURN value in lr.
 *
 * 2. PRIMASK raises the execution priority to 0. NMI (-2) and HardFault (-1) have fixed, more
 *    urgent priorities. BASEPRI 0 means "BASEPRI disabled".
 *
 * 3. A level-sensitive source re-asserts the interrupt as long as the peripheral's condition
 *    holds. You must clear the cause at the peripheral.
 */
