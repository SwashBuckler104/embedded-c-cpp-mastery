#include "api.h"

int cmp_i32_asc(const void *a, const void *b) {
    /* TODO: this is the classic broken comparator */
    const int32_t *x = a;
    const int32_t *y = b;
    return (int)((uint32_t)*x - (uint32_t)*y); /* wraps instead of UB, still wrong */
}

int cmp_task_by_priority_desc(const void *a, const void *b) {
    /* TODO */
    (void)a;
    (void)b;
    return 0;
}

int cmp_task_by_id(const void *a, const void *b) {
    /* TODO */
    (void)a;
    (void)b;
    return 0;
}

const task_info_t *find_task(const task_info_t *sorted_by_id, size_t n, uint16_t id) {
    /* TODO */
    (void)sorted_by_id;
    (void)n;
    (void)id;
    return NULL;
}
