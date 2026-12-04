/*
 * Exercise 04 - core (35 min) - Blocking terms: priority ceiling versus priority inheritance
 *
 * The Bᵢ in response-time analysis is how long task i can wait for a lower-priority task to
 * leave a critical section. Without a protocol it's unbounded (priority inversion:
 * medium-priority tasks preempt the holder indefinitely). The two standard protocols bound it
 * differently:
 *
 * - Priority inheritance (PIP): the holder runs at the priority of the highest task waiting for
 *   it. Task i can still be blocked once per lower-priority task and once per resource, so
 *   blocking can chain.
 * - Priority ceiling (PCP, and its immediate variant, also called the highest locker protocol):
 *   each resource has a ceiling, the highest priority of any task that uses it. Task i is
 *   blocked by at most one lower-priority critical section, on a resource whose ceiling is at
 *   or above i's priority. PCP also prevents deadlock.
 *
 *      resource ceiling: highest priority among its users      (task 0 = highest priority)
 *
 *        R0 SPI   used by 0, 2, 3   ceiling 0
 *        R1 log   used by 1, 3      ceiling 1
 *        R2 cfg   used by 2, 3      ceiling 2
 *
 *      A section of task j on resource r can block task i
 *      if and only if j is lower than i and ceiling(r) is i or higher.
 *
 * The exact rules are above; implement them in exercise.c. Up to 32 tasks and 32 resources.
 *
 * Follow-up: FreeRTOS mutexes implement priority inheritance, not ceilings. How would you get
 * ceiling-like behaviour on it?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define NO_CEILING 0xFFu

/* One critical section: task `task` holds resource `resource` for at most `length` us.
 * Tasks are numbered by priority: 0 is the highest. */
typedef struct {
    uint8_t task;
    uint8_t resource;
    uint32_t length;
} crit_section_t;

/* ===================== YOUR CODE ===================== */

/* ceiling[r] = the highest priority (lowest task number) of any task that uses resource r, or
 * NO_CEILING if no task uses it. */
void resource_ceilings(const crit_section_t *cs, size_t n_cs, size_t n_resources,
                       uint8_t *ceiling) {
    /* TODO */
    (void)cs;
    (void)n_cs;
    for (size_t r = 0; r < n_resources; r++) {
        ceiling[r] = NO_CEILING;
    }
}

/* Blocking terms under the priority ceiling protocol (immediate or original): task i can be
 * blocked by at most ONE critical section of a lower-priority task, on a resource whose ceiling
 * is i or higher. blocking[i] = the longest such section (0 if none). */
void pcp_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking) {
    /* TODO */
    (void)cs;
    (void)n_cs;
    (void)n_resources;
    for (size_t i = 0; i < n_tasks; i++) {
        blocking[i] = 0;
    }
}

/* Upper bound under priority inheritance: task i can be blocked once by each lower-priority task
 * AND at most once per resource, so the bound is the smaller of
 *   - the sum, over lower-priority tasks j, of j's longest section on a resource with ceiling <= i
 *   - the sum, over resources r with ceiling <= i, of the longest lower-priority section on r. */
void pip_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking) {
    /* TODO */
    (void)cs;
    (void)n_cs;
    (void)n_resources;
    for (size_t i = 0; i < n_tasks; i++) {
        blocking[i] = 0;
    }
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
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

/* Four tasks (0 highest), three resources:
 *   R0 SPI bus     used by tasks 0 (40 us) and 2 (100 us) and 3 (60 us)
 *   R1 log buffer  used by tasks 1 (30 us) and 3 (200 us)
 *   R2 config      used by tasks 2 (50 us) and 3 (80 us)          */
static const crit_section_t kCs[] = {
    {0, 0, 40}, {2, 0, 100}, {3, 0, 60}, {1, 1, 30}, {3, 1, 200}, {2, 2, 50}, {3, 2, 80},
};
enum { N_CS = sizeof kCs / sizeof kCs[0], N_TASKS = 4, N_RES = 4 };

static void test_ceilings(void) {
    uint8_t c[N_RES];
    resource_ceilings(kCs, N_CS, N_RES, c);
    check_eq((uintmax_t)c[0], 0u, __LINE__);
    check_eq((uintmax_t)c[1], 1u, __LINE__);
    check_eq((uintmax_t)c[2], 2u, __LINE__);
    check_eq((uintmax_t)c[3], (uintmax_t)NO_CEILING, __LINE__); /* unused resource */
}

static void test_priority_ceiling_blocks_at_most_once(void) {
    uint32_t b[N_TASKS];
    pcp_blocking(kCs, N_CS, N_TASKS, N_RES, b);
    check_eq((uintmax_t)b[0], 100u, __LINE__); /* task 2's SPI section */
    /* task 3's log section, or SPI via the ceiling: max is 200 */
    check_eq((uintmax_t)b[1], 200u, __LINE__);
    check_eq((uintmax_t)b[2], 200u, __LINE__); /* task 3: log (ceiling 1 <= 2), config, SPI */
    check_eq((uintmax_t)b[3], 0u, __LINE__);   /* nothing below the lowest task */
}

static void test_priority_inheritance_can_chain(void) {
    uint32_t b[N_TASKS];
    pip_blocking(kCs, N_CS, N_TASKS, N_RES, b);
    /* task 0: can be blocked once by task 2 (SPI 100) and once by task 3 (SPI 60) = 160,
     * and by resource: only SPI has ceiling 0, longest lower section 100. min = 100. */
    check_eq((uintmax_t)b[0], 100u, __LINE__);
    /* task 1: by task: task 2 max(SPI 100) + task 3 max(SPI 60, log 200) = 300;
     * by resource: SPI 100 + log 200 = 300. */
    check_eq((uintmax_t)b[1], 300u, __LINE__);
    /* task 2: only task 3 is lower: its longest section on R0, R1 or R2 is 200. By resource:
     * 60 + 200 + 80 = 340. min = 200. */
    check_eq((uintmax_t)b[2], 200u, __LINE__);
    check_eq((uintmax_t)b[3], 0u, __LINE__);
}

static void test_no_shared_resources_no_blocking(void) {
    const crit_section_t own[] = {{0, 0, 10}, {1, 1, 20}, {2, 2, 30}};
    uint32_t b[3];
    pcp_blocking(own, 3, 3, 3, b);
    check_eq((uintmax_t)(b[0] + b[1] + b[2]), 0u, __LINE__);
    pip_blocking(own, 3, 3, 3, b);
    check_eq((uintmax_t)(b[0] + b[1] + b[2]), 0u, __LINE__);
}

int main(void) {
    run("ceilings", test_ceilings);
    run("priority ceiling blocks at most once", test_priority_ceiling_blocks_at_most_once);
    run("priority inheritance can chain", test_priority_inheritance_can_chain);
    run("no shared resources no blocking", test_no_shared_resources_no_blocking);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Ceilings first: for each section, ceiling[r] = min(ceiling[r], task).
 *
 * 2. Why does the condition use the resource's ceiling and not "task i uses it"? A low task
 *    holding R0 inherits (or, under PCP, runs at) priority 0, so it delays every task between,
 *    including ones that never touch R0.
 *
 * 3. Raise the task's priority to the resource's ceiling with vTaskPrioritySet around the critical
 *    section (the immediate ceiling protocol), or protect very short sections by masking
 *    interrupts up to a ceiling with taskENTER_CRITICAL/BASEPRI, which is the immediate ceiling
 *    protocol applied to interrupts.
 */
