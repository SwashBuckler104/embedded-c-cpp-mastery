/*
 * Solution 02 - Quiz: what goes where?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "a", /*  1: The CPU has filled a transmit buffer in cacheable RAM and is about to start a
            DMA transfer from it. - "<n> <letter>" */
    "b", /*  2: The CPU is about to start a DMA transfer into a receive buffer in cacheable
            RAM. */
    "b", /*  3: The DMA-complete interrupt for that receive has fired; the CPU is about to
            read the buffer. */
    "c", /*  4: The descriptor (in non-cacheable RAM) has been written; next is the write to
            the engine's doorbell register. */
    "e", /*  5: A receive buffer lives in a region the MPU marks non-cacheable. The DMA-
            complete interrupt has fired; the CPU is about to read the buffer. */
    "d", /*  6: The CPU is about to execute WFI to sleep until the DMA-complete interrupt,
            and the last instruction before it wrote the DMA start register. */
    "f", /*  7: Two cores share a ring of descriptors in coherent memory, written with C11
            atomics: the producer has filled a descriptor and now sets its "ready" field. */
    "g", /*  8: The consumer core sees "ready" set and is about to read the descriptor's
            fields. */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xE40C292Cu,
    0xE70C2DE5u,
    0xE70C2DE5u,
    0xE60C2C52u,
    0xE00C22E0u,
    0xE10C2473u,
    0xE30C2799u,
    0xE20C2606u,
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

static void test_what_goes_where_quiz(void) { check_answers(); }

int main(void) {
    test_what_goes_where_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
