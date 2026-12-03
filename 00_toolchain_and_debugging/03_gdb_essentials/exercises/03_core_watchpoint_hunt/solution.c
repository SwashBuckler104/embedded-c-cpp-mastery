/*
 * Solution 03 - Watchpoint hunt: who corrupts the gain?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ============ PROGRAM (read it, run it, debug it: don't change it) ============ */

/* --- the subject: a configuration block written through a register-style
 * byte interface. Somewhere, one write lands on the wrong field. -------- */
typedef struct {
    uint16_t raw[8];   /* offsets 0..15  */
    float gain;        /* offsets 16..19 */
    uint16_t limit_ma; /* offsets 20..21 */
    uint8_t mode;      /* offset 22 */
    uint8_t deadband;  /* offset 23 */
} motor_cfg_t;

motor_cfg_t g_cfg;

/* Every update goes through here: a byte write at a byte offset (well
 * defined: any object may be accessed through unsigned char). */
__attribute__((noinline)) static void poke(size_t offset, uint8_t value) {
    if (offset < sizeof g_cfg) {
        ((unsigned char *)&g_cfg)[offset] = value;
    }
}

__attribute__((noinline)) static void store_sample(unsigned i) { poke((i % 8u) * 2u, (uint8_t)i); }
__attribute__((noinline)) static void update_limit(unsigned i) { poke(20, (uint8_t)(200u + i)); }
__attribute__((noinline)) static void select_mode(unsigned i) { poke(22, (uint8_t)(i % 3u)); }
__attribute__((noinline)) static void set_deadband(unsigned i) {
    /* deadband is at offset 23, but after a refactor this table entry is stale */
    static const uint8_t kOffsets[] = {23, 23, 23, 23, 23, 18};
    poke(kOffsets[i % 6u], (uint8_t)(i & 0x0Fu));
}
__attribute__((noinline)) static void trim_raw(unsigned i) { poke(1u + (i % 8u) * 2u, 0); }

typedef void (*job_fn)(unsigned);
static const job_fn kJobs[] = {store_sample, update_limit, select_mode, set_deadband, trim_raw};

__attribute__((noinline)) static void run_scheduler(unsigned iterations) {
    uint32_t seq = 7;
    for (unsigned i = 0; i < iterations; i++) {
        seq = seq * 1103515245u + 12345u;
        kJobs[(seq >> 16) % 5u](i);
    }
}

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "set_deadband", /* function */
    "5",            /* iteration */
    "18",           /* offset */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xFE080E71u,
    0x300CA0D0u,
    0x13EB1DACu,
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

static void test_find_who_corrupts_gain(void) {
    memset(&g_cfg, 0, sizeof g_cfg);
    g_cfg.gain = 1.5f;
    run_scheduler(200);
    check_answers();
}

int main(void) {
    test_find_who_corrupts_gain();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
