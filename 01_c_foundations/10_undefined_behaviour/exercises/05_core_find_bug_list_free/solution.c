#include <stdlib.h>

#include "api.h"

node_t *list_push_front(node_t *head, int32_t value) {
    node_t *n = malloc(sizeof *n);
    if (n == NULL) {
        return NULL;
    }
    n->value = value;
    n->next = head;
    return n;
}

void list_free(node_t *head) {
    node_t *n = head;
    while (n != NULL) {
        node_t *next = n->next; /* read before the node is gone */
        free(n);
        n = next;
    }
}

bool list_remove_first(node_t **head, int32_t value) {
    for (node_t **pp = head; *pp != NULL; pp = &(*pp)->next) {
        if ((*pp)->value == value) {
            node_t *victim = *pp;
            *pp = victim->next; /* unlink first ... */
            free(victim);       /* ... then free */
            return true;
        }
    }
    return false;
}

size_t list_length(const node_t *head) {
    size_t len = 0;
    for (; head != NULL; head = head->next) {
        len++;
    }
    return len;
}
