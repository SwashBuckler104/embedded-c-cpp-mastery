#ifndef LIST_FREE_API_H
#define LIST_FREE_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct node {
    struct node *next;
    int32_t value;
} node_t;
node_t *list_push_front(node_t *head, int32_t value);
void list_free(node_t *head);
bool list_remove_first(node_t **head, int32_t value);
size_t list_length(const node_t *head);
#endif
