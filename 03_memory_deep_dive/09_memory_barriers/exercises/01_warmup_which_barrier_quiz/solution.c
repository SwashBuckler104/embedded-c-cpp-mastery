/*
 * Solution 01 - Quiz: which barrier?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "dmb",      /*  1: A DMA descriptor is written to normal RAM, then the DMA engine's
                   doorbell register is written: the descriptor must be visible to the engine
                   first. */
    "dsb",      /*  2: An interrupt handler clears its peripheral's interrupt flag as its
                   last action: the write must reach the peripheral before the exception
                   returns. */
    "dsb+isb",  /*  3: The MPU has just been enabled: the next instruction must already run
                   under the new permissions. */
    "dsb+isb",  /*  4: CPACR has just been written to enable the FPU: the next instruction is
                   a floating-point one. */
    "dsb",      /*  5: All outstanding memory accesses must complete before the core enters
                   sleep with WFI. */
    "compiler", /*  6: Single core: keep the compiler from moving accesses to a variable
                   shared with an ISR out of a section where interrupts are disabled. */
    "dsb+isb",  /*  7: Code has just been copied into RAM, and the next instruction jumps to
                   it. */
    "isb",      /*  8: MSR CONTROL has just switched Thread mode to the process stack: the
                   next instruction must use it. */
    "none",     /*  9: Multicore Cortex-A: data is published with a C11 release store and
                   read after a C11 acquire load. Which extra barrier must you write? */
    "none",     /* 10: A variable is written and then read back by the same thread, with no
                   other observer. */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
