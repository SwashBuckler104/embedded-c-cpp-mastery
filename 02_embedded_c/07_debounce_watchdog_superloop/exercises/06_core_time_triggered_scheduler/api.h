#ifndef SCHED_API_H
#define SCHED_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define SCHED_MAX 8
typedef void (*task_fn)(void *ctx);
typedef struct {
    task_fn fn;
    void *ctx;
    uint32_t period;
    uint32_t next_due;
    uint32_t runs;
    uint32_t overruns;
} sched_task_t;
typedef struct {
    sched_task_t task[SCHED_MAX];
    size_t count;
    uint32_t (*now_ms)(void);
} sched_t;
void sched_init(sched_t *s, uint32_t (*now_ms)(void));
bool sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms);
size_t sched_run_once(sched_t *s);
#endif
