#ifndef COOP_SCHED_API_H
#define COOP_SCHED_API_H
#include <stdbool.h>
#include <stdint.h>
#define SCHED_MAX_TASKS 8
typedef void (*task_fn)(void *ctx);
typedef struct {
    task_fn fn;
    void *ctx;
    uint32_t period;
    uint32_t next_run;
    bool active;
} sched_task_t;
typedef struct {
    sched_task_t tasks[SCHED_MAX_TASKS];
    uint32_t now;
} scheduler_t;
void sched_init(scheduler_t *s, uint32_t start_tick);
bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay);
void sched_tick(scheduler_t *s);
void sched_run_pending(scheduler_t *s);
#endif
