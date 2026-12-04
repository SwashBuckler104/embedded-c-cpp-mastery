/*
 * Solution 06 - Quiz: caches
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "true",  /*  1: A cache miss loads a whole line, not just the bytes that were asked for. */
    "true",  /*  2: Traversing a C 2-D array column by column usually has worse locality than
                row by row. */
    "true",  /*  3: In a direct-mapped cache, two addresses exactly one cache size apart map
                to the same set. */
    "false", /*  4: Making a cache more associative removes all misses for a sequential scan
                larger than the cache. */
    "true",  /*  5: False sharing can slow programs down even though no data race exists. */
    "true",  /*  6: Before a DMA engine transmits a buffer the CPU wrote through a write-back
                cache, the cache lines must be cleaned. */
    "false", /*  7: Invalidating the cache lines of a receive buffer once, before the DMA
                starts, is always enough. */
    "true",  /*  8: A DMA buffer should start on a cache-line boundary and occupy whole
                lines. */
    "true",  /*  9: Placing DMA buffers in a memory region the MPU marks as non-cacheable
                avoids cache maintenance for them. */
    "false", /* 10: The Cortex-M4 has a data cache in the core. */
    "false", /* 11: volatile makes the compiler bypass the data cache. */
    "true",  /* 12: A write-through cache never has dirty lines. */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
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

static void test_cache_quiz(void) { check_answers(); }

int main(void) {
    test_cache_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
