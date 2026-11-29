#ifndef BUDGET_API_H
#define BUDGET_API_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t c, t, d; /* microseconds; d <= t */
} task_t;

/* `tasks` is schedulable and already in deadline-monotonic order (index 0 = highest priority).
 * A new task with period `t` and deadline `d` is inserted at its deadline-monotonic position
 * (after any existing task with the same deadline). Returns the largest WCET it can have with
 * EVERY task, old and new, still meeting its deadline (plain RTA: no blocking, no jitter), or 0
 * if not even 1 us fits. n <= 15. */
uint32_t max_new_task_wcet(const task_t *tasks, size_t n, uint32_t t, uint32_t d);
#endif
