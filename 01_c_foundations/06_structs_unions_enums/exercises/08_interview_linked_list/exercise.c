#include <stddef.h>

#include "api.h"

void list_insert_sorted(node_t **head, node_t *n) {
    /* TODO: walk a node_t ** to the insertion link */
    n->next = *head; /* stub: inserts at the front, unsorted */
    *head = n;
}

node_t *list_remove_key(node_t **head, int32_t key) {
    /* TODO */
    (void)head;
    (void)key;
    return NULL;
}

void list_reverse(node_t **head) {
    /* TODO */
    (void)head;
}

node_t *list_middle(node_t *head) {
    /* TODO */
    return head;
}
