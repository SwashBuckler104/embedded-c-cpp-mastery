#include "api.h"

#define CONTAINER_OF(ptr, type, member) \
    ((type *)(void *)((char *)(ptr) - offsetof(type, member)))

task_t *task_from_node(list_node_t *n) {
    return (n == NULL) ? NULL : CONTAINER_OF(n, task_t, node);
}

size_t count_at_least(list_node_t *head, uint8_t min_prio) {
    size_t count = 0;
    for (list_node_t *n = head; n != NULL; n = n->next) {
        if (task_from_node(n)->priority >= min_prio) {
            count++;
        }
    }
    return count;
}

task_t *highest_priority(list_node_t *head) {
    task_t *best = NULL;
    for (list_node_t *n = head; n != NULL; n = n->next) {
        task_t *t = task_from_node(n);
        if (best == NULL || t->priority > best->priority) {
            best = t;
        }
    }
    return best;
}
