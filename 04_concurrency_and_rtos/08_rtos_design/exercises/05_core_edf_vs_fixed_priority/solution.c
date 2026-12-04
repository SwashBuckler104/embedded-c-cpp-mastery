/*
 * Solution 05 - Simulate it: EDF versus fixed priority
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

enum { MAX_TASKS = 8 };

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
    uint32_t left[MAX_TASKS] = {0};     /* remaining work of the current job */
    uint32_t release[MAX_TASKS] = {0};  /* release time of the current job */
    size_t prev = n;                    /* task that ran in the previous tick */
    if (n > MAX_TASKS) {
        n = MAX_TASKS;
    }

    for (uint32_t t = 0; t < horizon; t++) {
        /* Was the job that ran last tick unfinished? (Check before releases: a new job of the
         * same task is a different job.) */
        bool prev_pending = prev < n && left[prev] > 0;
        for (size_t i = 0; i < n; i++) {
            if (t % tasks[i].t == 0) {
                if (left[i] > 0) {
                    r.misses++; /* the old job reached its deadline unfinished: drop it */
                    if (i == prev) {
                        prev_pending = false; /* dropped, not preempted */
                    }
                }
                left[i] = tasks[i].c;
                release[i] = t;
            }
        }

        size_t run = n;
        for (size_t i = 0; i < n; i++) {
            if (left[i] == 0) {
                continue;
            }
            if (run == n) {
                run = i;
            } else if (policy == SCHED_EDF &&
                       release[i] + tasks[i].t < release[run] + tasks[run].t) {
                run = i; /* strictly earlier deadline; ties keep the lower index */
            }
            if (policy == SCHED_FIXED_PRIORITY) {
                break; /* the first ready task is the highest priority */
            }
        }

        if (prev_pending && run != prev) {
            r.preemptions++;
        }
        if (timeline != NULL) {
            timeline[t] = run < n ? tasks[run].name : '.';
        }
        if (run < n && --left[run] == 0) {
            const uint32_t resp = t + 1 - release[run];
            if (resp > r.worst[run]) {
                r.worst[run] = resp;
            }
        }
        prev = run;
    }
    if (timeline != NULL) {
        timeline[horizon] = '\0';
    }
    return r;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
