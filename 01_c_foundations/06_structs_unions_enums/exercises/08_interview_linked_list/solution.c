#include <stddef.h>

#include "api.h"

void list_insert_sorted(node_t **head, node_t *n) {
    node_t **link = head; /* points at the pointer we may rewrite */
    while (*link != NULL && (*link)->key <= n->key) {
        link = &(*link)->next;
    }
    n->next = *link;
    *link = n;
}

node_t *list_remove_key(node_t **head, int32_t key) {
    for (node_t **link = head; *link != NULL; link = &(*link)->next) {
        if ((*link)->key == key) {
            node_t *found = *link;
            *link = found->next; /* same code for the head and any other node */
            found->next = NULL;
            return found;
        }
    }
    return NULL;
}

void list_reverse(node_t **head) {
    node_t *prev = NULL;
    node_t *cur = *head;
    while (cur != NULL) {
        node_t *next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    *head = prev;
}

node_t *list_middle(node_t *head) {
    node_t *slow = head;
    node_t *fast = head;
    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
    }
    return slow;
}
