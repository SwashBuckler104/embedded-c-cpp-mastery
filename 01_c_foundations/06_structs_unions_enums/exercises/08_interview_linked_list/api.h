#ifndef LINKED_LIST_API_H
#define LINKED_LIST_API_H
#include <stdint.h>
typedef struct node {
    int32_t key;
    struct node *next;
} node_t;
void list_insert_sorted(node_t **head, node_t *n);
node_t *list_remove_key(node_t **head, int32_t key);
void list_reverse(node_t **head);
node_t *list_middle(node_t *head);
#endif
