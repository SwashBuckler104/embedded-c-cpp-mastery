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
    for (node_t *n = head; n != NULL; n = n->next) {
        free(n);
    }
}

bool list_remove_first(node_t **head, int32_t value) {
    node_t *prev = NULL;
    for (node_t *n = *head; n != NULL; prev = n, n = n->next) {
        if (n->value == value) {
            free(n);
            if (prev == NULL) {
                *head = n->next;
            } else {
                prev->next = n->next;
            }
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
