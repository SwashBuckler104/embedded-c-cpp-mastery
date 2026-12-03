/*
 * Exercise 02 - warm-up (10 min) - Inspect values the source doesn't show
 *
 * The program below computes a sensor calibration at run time from a seed. You can't read
 * the values from the source, so stop the program at the right moment and look.
 *
 * Find, when calibration_done is called:
 *
 * 1. offset[3] (decimal)
 * 2. gain_q8 (decimal)
 * 3. checksum (hex, like 0x1a2b3c4d)
 *
 *     gdb ./exercise
 *     (gdb) break calibration_done
 *     (gdb) run
 *     ...
 *
 * Adding a printf would also work, but on target hardware, rebuilding and reflashing to see one
 * value is slow. Being fluent at reading state in the debugger is the skill here.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 exercise.c -o exercise && ./exercise
 *
 *   Run it under gdb (gdb ./exercise) to find the answers, fill in the answers[]
 *   array below, then build and run again. Each answer prints PASS or FAIL.
 *   solution.c has the answers.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ============ PROGRAM (read it, run it, debug it: don't change it) ============ */

/* --- the subject: a calibration computed at run time ------------------- */
typedef struct {
    int16_t offset[6];  /* per-axis offsets, raw counts */
    uint16_t gain_q8;   /* gain in Q8.8 */
    uint32_t checksum;
} cal_t;

volatile uint32_t g_sink;

static uint32_t lcg(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 16;
}

__attribute__((noinline)) static void calibrate(cal_t *c, uint32_t seed) {
    uint32_t s = seed;
    for (int i = 0; i < 6; i++) {
        c->offset[i] = (int16_t)((int32_t)(lcg(&s) % 2001u) - 1000);
    }
    c->gain_q8 = (uint16_t)(256u + lcg(&s) % 128u);
    c->checksum = 0;
    for (int i = 0; i < 6; i++) {
        c->checksum = (c->checksum << 5 | c->checksum >> 27) ^ (uint16_t)c->offset[i];
    }
    c->checksum ^= c->gain_q8;
}

/* Put a breakpoint here: when it is hit, *c is complete. */
__attribute__((noinline)) static void calibration_done(const cal_t *c) { g_sink = c->checksum; }

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /* offset3 */
    "?", /* gain_q8 */
    "?", /* checksum */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xAEE2B920u,
    0x2DDB3248u,
    0x3559DFCDu,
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

static void test_inspect_values_with_gdb(void) {
    cal_t c;
    calibrate(&c, 0x5EEDu);
    calibration_done(&c);
    check_answers();
}

int main(void) {
    test_inspect_values_with_gdb();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. At the breakpoint, c is a pointer parameter: p c->offset[3], or p *c to see everything.
 *
 * 2. p/x c->checksum prints in hex, and p/d forces decimal.
 *
 * 3. Values are the same in every build of this repository: the arithmetic is fully defined and
 *    doesn't depend on the compiler or optimisation level.
 */
