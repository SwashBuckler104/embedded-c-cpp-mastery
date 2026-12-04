/*
 * Exercise 05 - core (40 min) - Simulate it: EDF versus fixed priority
 *
 * Fixed-priority scheduling (what FreeRTOS, Zephyr and most RTOSes do) can guarantee deadlines
 * only up to the Liu & Layland bound in general, though often more for a specific set. Earliest
 * deadline first (EDF), which always runs the job whose absolute deadline is soonest, meets
 * every implicit deadline as long as U ≤ 1. Write a tick-level simulator for both and see the
 * difference:
 *
 *      A: C=2 T=4,  B: C=3 T=6   (U = 1.0)
 *
 *      fixed priority (A > B):   A A B B A A B ...
 *                                B's first job needs 3 ticks by t=6: it gets 2. Miss.
 *      EDF:                      A A B B B A A B A A B B   every deadline met
 *
 * The rules (release at multiples of T, drop a job that misses, EDF tie-break, what counts as a
 * preemption) are above. Implement it in exercise.c.
 *
 * Follow-ups:
 *
 * 1. If EDF is better, why do almost all RTOSes use fixed priorities?
 * 2. What happens to each policy under overload (U > 1)?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char name;
    uint32_t c, t; /* ticks; implicit deadline (d = t) */
} task_t;

typedef enum { SCHED_FIXED_PRIORITY, SCHED_EDF } policy_t;

typedef struct {
    uint32_t misses;         /* jobs still unfinished at their deadline */
    uint32_t worst[8];       /* worst response time per task (of completed jobs) */
    uint32_t preemptions;    /* times a running job was replaced by another before finishing */
} sim_result_t;

/* ===================== YOUR CODE ===================== */

/* Simulates `horizon` ticks from t = 0 with every task released at 0. Up to 8 tasks.
 *  - SCHED_FIXED_PRIORITY: tasks[0] has the highest priority.
 *  - SCHED_EDF: the ready job with the earliest absolute deadline runs; ties go to the lower
 *    task index.
 * A job that misses its deadline is counted and then dropped (its remaining work is abandoned
 * when the next job of the same task is released). timeline (horizon + 1 chars, may be NULL) gets
 * the running task's name per tick, or '.' when idle. */
sim_result_t simulate(const task_t *tasks, size_t n, policy_t policy, uint32_t horizon,
                      char *timeline) {
    sim_result_t r = {0, {0}, 0};
    /* TODO */
    (void)tasks;
    (void)n;
    (void)policy;
    (void)horizon;
    if (timeline != NULL) {
        timeline[0] = '\0';
    }
    return r;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_fixed_priority_matches_the_lesson_timeline(void) {
    const task_t set[] = {{'A', 1, 4}, {'B', 2, 6}, {'C', 3, 12}};
    char tl[13];
    const sim_result_t r = simulate(set, 3, SCHED_FIXED_PRIORITY, 12, tl);
    check_str(tl, "ABBCACBBAC..", __LINE__);
    check_eq((uintmax_t)r.misses, 0u, __LINE__);
    check_eq((uintmax_t)r.worst[2], 10u, __LINE__);
    check_eq((uintmax_t)r.preemptions, 2u, __LINE__); /* C at t=4 and t=6 */
}

static void test_full_utilisation_fixed_priority_misses_edf_does_not(void) {
    const task_t set[] = {{'A', 2, 4}, {'B', 3, 6}}; /* U = 0.5 + 0.5 = 1.0 */
    char tl[13];
    const sim_result_t fp = simulate(set, 2, SCHED_FIXED_PRIORITY, 12, tl);
    check(fp.misses >= 1u, __LINE__);
    const sim_result_t edf = simulate(set, 2, SCHED_EDF, 12, tl);
    check_eq((uintmax_t)edf.misses, 0u, __LINE__);
    check_str(tl, "AABBBAABAABB", __LINE__);
    check_eq((uintmax_t)edf.worst[1], 6u, __LINE__);
}

static void test_edf_ties_go_to_the_lower_index(void) {
    const task_t set[] = {{'X', 1, 2}, {'Y', 1, 2}};
    char tl[5];
    const sim_result_t r = simulate(set, 2, SCHED_EDF, 4, tl);
    check_str(tl, "XYXY", __LINE__);
    check_eq((uintmax_t)r.misses, 0u, __LINE__);
    check_eq((uintmax_t)r.preemptions, 0u, __LINE__);
}

static void test_overload_misses_under_both(void) {
    const task_t set[] = {{'A', 3, 4}, {'B', 2, 5}}; /* U = 1.15 */
    const sim_result_t fp = simulate(set, 2, SCHED_FIXED_PRIORITY, 20, NULL);
    const sim_result_t edf = simulate(set, 2, SCHED_EDF, 20, NULL);
    check(fp.misses > 0u, __LINE__);
    check(edf.misses > 0u, __LINE__);
}

static void test_idle_ticks(void) {
    const task_t set[] = {{'S', 1, 5}};
    char tl[11];
    const sim_result_t r = simulate(set, 1, SCHED_EDF, 10, tl);
    check_str(tl, "S....S....", __LINE__);
    check_eq((uintmax_t)r.worst[0], 1u, __LINE__);
}

int main(void) {
    run("fixed priority matches the lesson timeline",
        test_fixed_priority_matches_the_lesson_timeline);
    run("full utilisation fixed priority misses edf does not",
        test_full_utilisation_fixed_priority_misses_edf_does_not);
    run("edf ties go to the lower index", test_edf_ties_go_to_the_lower_index);
    run("overload misses under both", test_overload_misses_under_both);
    run("idle ticks", test_idle_ticks);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Keep, per task, the remaining work of its current job and the job's release time. Each tick:
 *    release jobs whose period starts (counting a miss if the previous job isn't done), pick a
 *    job, run it for one tick, record its response time if it finished.
 *
 * 2. A preemption: the job that ran in the previous tick still has work left, but a different job
 *    runs in this tick.
 *
 * 3. 1. Fixed priorities are simple to implement (a ready list per priority, O(1) selection), easy
 *       to reason about per task, cheap at run time, and supported by the analysis tools and
 *       safety standards. EDF needs deadline bookkeeping on every release, and its behaviour on
 *       overload is worse.
 *    2. Under fixed priorities, overload hits the lowest-priority tasks first, predictably; the
 *       important high-priority work keeps its deadlines. Under EDF, overload can cascade: every
 *       task starts missing (the "domino effect"), which is why EDF systems need admission
 *       control.
 */
