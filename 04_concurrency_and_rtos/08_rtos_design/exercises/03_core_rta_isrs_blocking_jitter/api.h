#ifndef RTA_API_H
#define RTA_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t c; /* worst-case execution time */
    uint32_t t; /* period (or minimum inter-arrival time) */
    uint32_t d; /* relative deadline, d <= t */
    uint32_t j; /* release jitter */
    uint32_t b; /* blocking: longest lower-priority critical section it can wait for */
} rt_task_t;  /* all times in microseconds */

typedef struct {
    uint32_t c; /* handler WCET */
    uint32_t t; /* minimum time between two interrupts */
} isr_t;

/* Sorts deadline-monotonically: shorter deadline first; equal deadlines keep their order. */
void dm_sort(rt_task_t *tasks, size_t n);

/* Response-time analysis of tasks[] in their current order (index 0 = highest priority).
 * Every ISR preempts every task. Each task job also pays `cs` twice (switch in, switch out), so
 * its effective execution time is c + 2 * cs, both for itself and as interference. resp[i] gets
 * the response time (including its own jitter), or UINT32_MAX if it exceeds d. Returns true if
 * every task meets its deadline. */
bool rta_analyse(const isr_t *isrs, size_t n_isr, const rt_task_t *tasks, size_t n, uint32_t cs,
                 uint32_t *resp);
#endif
