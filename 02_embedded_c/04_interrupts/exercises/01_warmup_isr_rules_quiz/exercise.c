/*
 * Exercise 01 - warm-up (5-10 min) - Quiz: what may an interrupt handler do?
 *
 * For each action inside an interrupt service routine on a Cortex-M running bare metal or
 * FreeRTOS, answer ok, avoid (legal, but harms latency or robustness, so do it in a task
 * instead), or never (wrong: can deadlock, corrupt or crash).
 *
 *   #   Action in an ISR
 *   1   read the peripheral's data register and push the byte into a lock-free ring buffer
 *   2   call malloc to allocate a buffer for the message
 *   3   call printf to log the event over a UART
 *   4   take a mutex that the main loop also uses
 *   5   clear the peripheral's interrupt flag
 *   6   busy-wait 2 ms for a sensor to finish a conversion
 *   7   call xQueueSendFromISR and then portYIELD_FROM_ISR
 *   8   call vTaskDelay(10)
 *   9   set a volatile flag that the main loop polls
 *   10  compute an FFT over 1024 samples
 *   11  increment a counter shared with the main loop, when the main loop's own
 *       read-modify-write of it runs inside a critical section
 *   12  call xQueueSend (the non-FromISR version) with a timeout of 0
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
    "?", /*  1: read the peripheral's data register and push the byte into a lock-free ring
            buffer */
    "?", /*  2: call malloc to allocate a buffer for the message */
    "?", /*  3: call printf to log the event over a UART */
    "?", /*  4: take a mutex that the main loop also uses */
    "?", /*  5: clear the peripheral's interrupt flag */
    "?", /*  6: busy-wait 2 ms for a sensor to finish a conversion */
    "?", /*  7: call xQueueSendFromISR and then portYIELD_FROM_ISR */
    "?", /*  8: call vTaskDelay(10) */
    "?", /*  9: set a volatile flag that the main loop polls */
    "?", /* 10: compute an FFT over 1024 samples */
    "?", /* 11: increment a counter shared with the main loop, when the main loop's own read-
            modify-write of it runs inside a critical section */
    "?", /* 12: call xQueueSend (the non-FromISR version) with a timeout of 0 */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x663437AFu,
    0x0AC95089u,
    0x0AC95089u,
    0x0AC95089u,
    0x663437AFu,
    0x2F55069Eu,
    0x663437AFu,
    0x0AC95089u,
    0x663437AFu,
    0x2F55069Eu,
    0x663437AFu,
    0x0AC95089u,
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

static void test_isr_rules_quiz(void) { check_answers(); }

int main(void) {
    test_isr_rules_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. An ISR can't block: no mutexes, delays or blocking queue operations. Anything that might wait
 *    for the code it interrupted can deadlock.
 *
 * 2. malloc and printf aren't reentrant in most C libraries, and they're slow and unbounded in
 *    time.
 *
 * 3. FreeRTOS: only APIs ending in FromISR may be called from an interrupt, even with a zero
 *    timeout.
 */
