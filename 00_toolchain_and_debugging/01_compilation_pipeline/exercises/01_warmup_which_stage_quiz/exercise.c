/*
 * Exercise 01 - warm-up (5-10 min) - Quiz: which stage of the build reports it?
 *
 * For each message or artefact, name the stage of the toolchain that produces it:
 *
 * - p: preprocessor (cpp, gcc -E)
 * - c: compiler proper (C to assembly, gcc -S)
 * - a: assembler (as, gcc -c on a .s file)
 * - l: linker (ld, the final gcc step)
 * - r: run time (the program is already built and running)
 *
 *   #   Message or artefact
 *   1   fatal error: sensor.h: No such file or directory
 *   2   error: expected ';' before 'return'
 *   3   undefined reference to 'sensor_read_mg'
 *   4   multiple definition of 'g_config'; first defined here
 *   5   warning: unused variable 'tmp' [-Wunused-variable]
 *   6   a .o file whose calls to other files' functions are still unresolved relocations
 *   7   #error "unsupported MCU" firing
 *   8   region 'FLASH' overflowed by 1204 bytes
 *   9   Segmentation fault (core dumped)
 *   10  error: implicit declaration of function 'sensor_init'
 *   11  the .map file listing every symbol's final address
 *   12  warning: "BAUD" redefined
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
    "?", /*  1: fatal error: sensor.h: No such file or directory */
    "?", /*  2: error: expected ';' before 'return' */
    "?", /*  3: undefined reference to 'sensor_read_mg' */
    "?", /*  4: multiple definition of 'g_config'; first defined here */
    "?", /*  5: warning: unused variable 'tmp' [-Wunused-variable] */
    "?", /*  6: a .o file whose calls to other files' functions are still unresolved
            relocations */
    "?", /*  7: #error "unsupported MCU" firing */
    "?", /*  8: region 'FLASH' overflowed by 1204 bytes */
    "?", /*  9: Segmentation fault (core dumped) */
    "?", /* 10: error: implicit declaration of function 'sensor_init' */
    "?", /* 11: the .map file listing every symbol's final address */
    "?", /* 12: warning: "BAUD" redefined */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xF50C43EFu,
    0xE60C2C52u,
    0xE90C310Bu,
    0xE90C310Bu,
    0xE60C2C52u,
    0xE40C292Cu,
    0xF50C43EFu,
    0xE90C310Bu,
    0xF70C4715u,
    0xE60C2C52u,
    0xE90C310Bu,
    0xF50C43EFu,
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

static void test_which_stage_quiz(void) { check_answers(); }

int main(void) {
    test_which_stage_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The preprocessor only knows about # directives, macros and files. It has never heard of a
 *    semicolon or a function call.
 *
 * 2. The compiler sees one translation unit at a time. Anything that needs all the object files at
 *    once (missing or duplicate definitions, memory regions, final addresses) is the linker's job.
 *
 * 3. The assembler turns .s into a .o. It can't resolve references to symbols defined in other
 *    files, so it leaves relocations for the linker.
 */
