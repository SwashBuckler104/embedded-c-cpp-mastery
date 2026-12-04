/*
 * Exercise 02 - warm-up (10 min) - Quiz: name the bug from its symptom
 *
 * For each symptom, name the most likely bug class from this list: overflow, use-after-free,
 * double-free, uninitialised, leak, dangling-stack, stack-overflow, misaligned. For the last
 * question, name a tool.
 *
 *   #   Symptom
 *   1   A variable in .bss changes whenever the array declared just before it is written.
 *   2   Free heap shrinks by the same amount every time a request fails, and never recovers.
 *   3   A struct returned by pointer from a function holds garbage that differs from run to
 *       run; the struct was a local variable of that function.
 *   4   Valgrind: "Conditional jump or move depends on uninitialised value(s)".
 *   5   glibc aborts with "free(): double free detected in tcache 2".
 *   6   A HardFault in a deeply nested call path, with STKERR set in the CFSR.
 *   7   A UsageFault with UNALIGNED set, reading a uint32_t at offset 1 of a received byte buffer.
 *   8   A message read from a pool slot has been overwritten by the next message that arrived.
 *   9   A debug heap reports a damaged canary when a block is freed.
 *   10  Which tool finds reads of uninitialised heap memory in a GCC build? (ASan doesn't.)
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
    "?", /*  1: A variable in .bss changes whenever the array declared just before it is
            written. */
    "?", /*  2: Free heap shrinks by the same amount every time a request fails, and never
            recovers. */
    "?", /*  3: A struct returned by pointer from a function holds garbage that differs from
            run to run; the struct was a local variable of that function. */
    "?", /*  4: Valgrind: "Conditional jump or move depends on uninitialised value(s)". */
    "?", /*  5: glibc aborts with "free(): double free detected in tcache 2". */
    "?", /*  6: A HardFault in a deeply nested call path, with STKERR set in the CFSR. */
    "?", /*  7: A UsageFault with UNALIGNED set, reading a uint32_t at offset 1 of a received
            byte buffer. */
    "?", /*  8: A message read from a pool slot has been overwritten by the next message that
            arrived. */
    "?", /*  9: A debug heap reports a damaged canary when a block is freed. */
    "?", /* 10: Which tool finds reads of uninitialised heap memory in a GCC build? (ASan
            doesn't.) */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x995CA76Bu,
    0x2948D20Eu,
    0xF7522AC0u,
    0xF3EBCE9Bu,
    0x68E3679Du,
    0x67263A24u,
    0xA4EBC4A4u,
    0x46364C90u,
    0x995CA76Bu,
    0xC19D8D6Au,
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

static void test_symptom_quiz(void) { check_answers(); }

int main(void) {
    test_symptom_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A pool slot is just memory with an owner. Reading a slot after giving it back is a use after
 *    free, even with no malloc anywhere.
 *
 * 2. Clang has MemorySanitizer for uninitialised reads; with GCC the usual tool is Valgrind's
 *    default tool, Memcheck.
 */
