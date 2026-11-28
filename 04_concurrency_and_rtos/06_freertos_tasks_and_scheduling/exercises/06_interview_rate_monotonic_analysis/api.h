#ifndef RMA_API_H
#define RMA_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t period;
    uint32_t wcet;
} rt_task_t;
double rm_utilisation(const rt_task_t *t, size_t n);
double rm_bound(size_t n);
bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp);
#endif
