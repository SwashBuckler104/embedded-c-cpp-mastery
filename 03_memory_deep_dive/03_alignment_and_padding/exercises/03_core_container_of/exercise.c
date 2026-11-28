#include "api.h"

task_t *task_from_node(list_node_t *n) {
    return (task_t *)(void *)n; /* TODO: wrong unless node is the first member */
}

size_t count_at_least(list_node_t *head, uint8_t min_prio) {
    (void)head;
    (void)min_prio;
    return 0; /* TODO */
}

task_t *highest_priority(list_node_t *head) {
    (void)head;
    return NULL; /* TODO */
}
