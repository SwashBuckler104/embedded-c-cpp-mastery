#ifndef COMPARATORS_API_H
#define COMPARATORS_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint16_t id;
    int32_t priority;
    const char *name;
} task_info_t;
int cmp_i32_asc(const void *a, const void *b);
int cmp_task_by_priority_desc(const void *a, const void *b);
int cmp_task_by_id(const void *a, const void *b);
const task_info_t *find_task(const task_info_t *sorted_by_id, size_t n, uint16_t id);
#endif
