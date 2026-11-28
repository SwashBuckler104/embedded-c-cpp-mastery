#include <stdlib.h>

#include "api.h"

static int cmp3(int64_t x, int64_t y) { return (x > y) - (x < y); }

int cmp_i32_asc(const void *a, const void *b) {
    const int32_t *x = a;
    const int32_t *y = b;
    return (*x > *y) - (*x < *y);
}

int cmp_task_by_priority_desc(const void *a, const void *b) {
    const task_info_t *x = a;
    const task_info_t *y = b;
    int by_prio = cmp3(y->priority, x->priority); /* reversed: descending */
    return by_prio != 0 ? by_prio : cmp3(x->id, y->id);
}

int cmp_task_by_id(const void *a, const void *b) {
    const task_info_t *x = a;
    const task_info_t *y = b;
    return cmp3(x->id, y->id);
}

const task_info_t *find_task(const task_info_t *sorted_by_id, size_t n, uint16_t id) {
    task_info_t key = {.id = id};
    return bsearch(&key, sorted_by_id, n, sizeof *sorted_by_id, cmp_task_by_id);
}
