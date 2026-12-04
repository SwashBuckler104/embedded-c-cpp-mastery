/*
 * Exercise 01 - warm-up (10 min) - Quiz: which barrier?
 *
 * For each situation on a Cortex-M (or, where stated, a multicore Cortex-A), name the weakest
 * barrier that is architecturally required. Answer with one of: none, compiler, dmb, dsb, isb,
 * dsb+isb.
 *
 *   #   Situation
 *   1   A DMA descriptor is written to normal RAM, then the DMA engine's doorbell register is
 *       written: the descriptor must be visible to the engine first.
 *   2   An interrupt handler clears its peripheral's interrupt flag as its last action: the
 *       write must reach the peripheral before the exception returns.
 *   3   The MPU has just been enabled: the next instruction must already run under the new
 *       permissions.
 *   4   CPACR has just been written to enable the FPU: the next instruction is a floating-point
 *       one.
 *   5   All outstanding memory accesses must complete before the core enters sleep with WFI.
 *   6   Single core: keep the compiler from moving accesses to a variable shared with an ISR
 *       out of a section where interrupts are disabled.
 *   7   Code has just been copied into RAM, and the next instruction jumps to it.
 *   8   MSR CONTROL has just switched Thread mode to the process stack: the next instruction
 *       must use it.
 *   9   Multicore Cortex-A: data is published with a C11 release store and read after a C11
 *       acquire load. Which extra barrier must you write?
 *   10  A variable is written and then read back by the same thread, with no other observer.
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
    "?", /*  1: A DMA descriptor is written to normal RAM, then the DMA engine's doorbell
            register is written: the descriptor must be visible to the engine first. */
    "?", /*  2: An interrupt handler clears its peripheral's interrupt flag as its last
            action: the write must reach the peripheral before the exception returns. */
    "?", /*  3: The MPU has just been enabled: the next instruction must already run under
            the new permissions. */
    "?", /*  4: CPACR has just been written to enable the FPU: the next instruction is a
            floating-point one. */
    "?", /*  5: All outstanding memory accesses must complete before the core enters sleep
            with WFI. */
    "?", /*  6: Single core: keep the compiler from moving accesses to a variable shared with
            an ISR out of a section where interrupts are disabled. */
    "?", /*  7: Code has just been copied into RAM, and the next instruction jumps to it. */
    "?", /*  8: MSR CONTROL has just switched Thread mode to the process stack: the next
            instruction must use it. */
    "?", /*  9: Multicore Cortex-A: data is published with a C11 release store and read after
            a C11 acquire load. Which extra barrier must you write? */
    "?", /* 10: A variable is written and then read back by the same thread, with no other
            observer. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xF16D4B88u,
    0xC1235E46u,
    0x38AB614Bu,
    0x38AB614Bu,
    0xC1235E46u,
    0xC70AC284u,
    0x38AB614Bu,
    0x9A09D855u,
    0xADA7AFDBu,
    0xADA7AFDBu,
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

static void test_which_barrier_quiz(void) { check_answers(); }

int main(void) {
    test_which_barrier_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. DMB orders memory accesses relative to each other. DSB also waits for them to complete before
 *    any later instruction executes. ISB flushes the pipeline so later instructions are fetched
 *    again, in the new context (MPU, FPU, CONTROL, freshly written code).
 *
 * 2. C11 atomics with release/acquire already make the compiler emit the barriers the CPU needs. A
 *    compiler barrier emits no instruction at all: it only constrains the compiler, which is all a
 *    single-core ISR handshake needs once the interrupt mask is right.
 */
