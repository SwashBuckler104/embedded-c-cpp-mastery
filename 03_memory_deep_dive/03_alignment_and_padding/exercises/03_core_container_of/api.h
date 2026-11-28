#ifndef CONTAINER_OF_API_H
#define CONTAINER_OF_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct list_node {
    struct list_node *next;
} list_node_t;
typedef struct {
    uint32_t id;
    uint8_t priority;
    list_node_t node;
    char name[8];
} task_t;
task_t *task_from_node(list_node_t *n);
size_t count_at_least(list_node_t *head, uint8_t min_prio);
task_t *highest_priority(list_node_t *head);
#endif
