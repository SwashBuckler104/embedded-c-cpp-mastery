/*
 * Exercise 01 - warm-up (5-10 min) - Quiz: which section?
 *
 * For a Cortex-M firmware image built with GCC, name where each object or piece of code ends
 * up: text, rodata, data, bss, stack, heap, or none (it occupies no memory of its own).
 *
 *     const uint8_t kGamma[256] = {...};          // 1
 *     uint32_t g_baud = 115200;                   // 2
 *     static uint8_t s_dma_buf[1024];             // 3
 *     uint32_t g_errors = 0;                      // 4  (explicitly zero)
 *     void uart_isr(void) { ... }                 // 5  (the function's code)
 *     const char *g_name = "imu";                 // 6  (the pointer g_name itself)
 *     // 7: the characters of "imu" from line 6
 *     int f(int x) {
 *         int y = x * 2;                          // 8
 *         static int calls;                       // 9
 *         uint8_t *p = malloc(16);                // 10 (the 16 bytes p points to)
 *         enum { kMax = 10 };                     // 11 (kMax)
 *         ...
 *     }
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
    "?", /* item 1 */
    "?", /* item 2 */
    "?", /* item 3 */
    "?", /* item 4 */
    "?", /* item 5 */
    "?", /* item 6 */
    "?", /* item 7 */
    "?", /* item 8 */
    "?", /* item 9 */
    "?", /* item 10 */
    "?", /* item 11 */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xAC27DB8Eu,
    0xD872E2A5u,
    0x5FE47883u,
    0x5FE47883u,
    0xBDE64E3Eu,
    0xD872E2A5u,
    0xAC27DB8Eu,
    0x625163FFu,
    0x5FE47883u,
    0x266938DFu,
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

static void test_section_quiz(void) { check_answers(); }

int main(void) {
    test_section_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. const objects with static storage go to .rodata. But a pointer to const is not itself const.
 *
 * 2. Zero-initialised statics (explicitly = 0 or no initialiser) go to .bss, because storing zeros
 *    in flash would waste space.
 *
 * 3. Enumeration constants are compile-time values, like #define. They have no address.
 */
