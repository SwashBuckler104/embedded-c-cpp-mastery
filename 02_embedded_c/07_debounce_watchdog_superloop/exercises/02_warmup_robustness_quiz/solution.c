/*
 * Solution 02 - Quiz: debouncing, watchdogs and super-loops
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "false", /*  1: A GPIO edge interrupt alone is a good way to count presses of a
                mechanical button. */
    "true",  /*  2: Typical contact bounce lasts on the order of milliseconds. */
    "false", /*  3: Kicking the watchdog from a periodic timer interrupt, unconditionally,
                proves the main loop is still running. */
    "true",  /*  4: A window watchdog also resets the system if it is kicked too early. */
    "true",  /*  5: A good watchdog design kicks only after every monitored task has reported
                progress since the last kick. */
    "true",  /*  6: In a super-loop, one job that blocks for 50 ms delays every other job by
                50 ms. */
    "false", /*  7: last = now; and last += period; keep a periodic job's long-term rate
                equally exact when passes run late. */
    "true",  /*  8: Firmware should record the reset cause (power-on, watchdog, brown-out,
                software) at start-up. */
    "true",  /*  9: Debouncing can be done in hardware with an RC filter and a Schmitt-
                trigger input. */
    "false", /* 10: Disabling the watchdog during a long flash erase is safe practice in
                production firmware. */
    "true",  /* 11: A state machine that handles every (state, event) pair explicitly,
                including "ignore", is easier to verify than nested ifs on several boolean
                flags. */
    "true",  /* 12: The independent watchdog runs from its own oscillator, so it keeps
                working if the main clock fails. */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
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

static void test_robustness_quiz(void) { check_answers(); }

int main(void) {
    test_robustness_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
