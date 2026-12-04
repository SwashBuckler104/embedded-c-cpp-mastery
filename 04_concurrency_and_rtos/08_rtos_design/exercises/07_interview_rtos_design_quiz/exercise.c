/*
 * Exercise 07 - interview (15 min) - Quiz: real-time design
 *
 * Answer true or false.
 *
 *   #   Statement
 *   1   A task set with total utilisation 0.9 can never be scheduled with rate-monotonic
 *       priorities.
 *   2   Under rate-monotonic priorities, a task set whose periods are all harmonic (each
 *       divides the next) is schedulable whenever U ≤ 1.
 *   3   The worst-case response time of a task under fixed priorities occurs when it's released
 *       together with all higher-priority tasks (the critical instant), assuming no release
 *       offsets.
 *   4   When deadlines are shorter than periods, rate-monotonic priority assignment is optimal
 *       among fixed-priority schemes.
 *   5   Under the priority ceiling protocol, a task can be blocked by at most one
 *       lower-priority critical section per job.
 *   6   Priority inheritance prevents deadlock caused by two tasks locking two mutexes in
 *       opposite orders.
 *   7   An ISR's execution time should be included in the response-time analysis of every task
 *       it can preempt.
 *   8   Release jitter of a high-priority task can increase the worst-case response time of
 *       lower-priority tasks.
 *   9   Raising a task's priority always reduces the worst-case response time of every task in
 *       the system.
 *   10  Moving work from an ISR into a high-priority task can lower worst-case interrupt
 *       latency for other interrupts.
 *   11  EDF can schedule any set of independent periodic tasks with implicit deadlines and U ≤
 *       1 on one core.
 *   12  Output jitter of a control task (variation in when its output is written) can be
 *       reduced by writing outputs at a fixed point, for example at the start of the next
 *       period.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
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
    "?", /*  1: A task set with total utilisation 0.9 can never be scheduled with rate-
            monotonic priorities. */
    "?", /*  2: Under rate-monotonic priorities, a task set whose periods are all harmonic
            (each divides the next) is schedulable whenever U ≤ 1. */
    "?", /*  3: The worst-case response time of a task under fixed priorities occurs when
            it's released together with all higher-priority tasks (the critical instant),
            assuming no release offsets. */
    "?", /*  4: When deadlines are shorter than periods, rate-monotonic priority assignment
            is optimal among fixed-priority schemes. */
    "?", /*  5: Under the priority ceiling protocol, a task can be blocked by at most one
            lower-priority critical section per job. */
    "?", /*  6: Priority inheritance prevents deadlock caused by two tasks locking two
            mutexes in opposite orders. */
    "?", /*  7: An ISR's execution time should be included in the response-time analysis of
            every task it can preempt. */
    "?", /*  8: Release jitter of a high-priority task can increase the worst-case response
            time of lower-priority tasks. */
    "?", /*  9: Raising a task's priority always reduces the worst-case response time of
            every task in the system. */
    "?", /* 10: Moving work from an ISR into a high-priority task can lower worst-case
            interrupt latency for other interrupts. */
    "?", /* 11: EDF can schedule any set of independent periodic tasks with implicit
            deadlines and U ≤ 1 on one core. */
    "?", /* 12: Output jitter of a control task (variation in when its output is written) can
            be reduced by writing outputs at a fixed point, for example at the start of the
            next period. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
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

static void test_rtos_design_quiz(void) { check_answers(); }

int main(void) {
    test_rtos_design_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The Liu & Layland bound is sufficient, not necessary. Harmonic periods are the best case.
 *
 * 2. Deadlock from opposite lock orders has nothing to do with priorities: no protocol that only
 *    changes priorities can resolve a cycle of waiting tasks, except one that prevents the cycle
 *    from forming in the first place.
 *
 * 3. Priorities are a zero-sum game: what one task gains in response time, the tasks it now
 *    preempts lose.
 */
