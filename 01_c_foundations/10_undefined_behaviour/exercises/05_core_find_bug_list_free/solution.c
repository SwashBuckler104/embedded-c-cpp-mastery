/*
 * Solution 05 - Find the bug: freeing a linked list
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct node {
    struct node *next;
    int32_t value;
} node_t;

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static node_t *build(int32_t n) {
    node_t *head = NULL;
    for (int32_t i = n; i >= 1; i--) {
        node_t *h = list_push_front(head, i);
        if (h == NULL) {
            list_free(head);
            return NULL;
        }
        head = h;
    }
    return head; /* 1, 2, ..., n */
}

static void test_free_whole_list(void) {
    node_t *head = build(10);
    if (!check(head != NULL, __LINE__)) return;
    check_eq((uintmax_t)list_length(head), 10, __LINE__);
    list_free(head);
    list_free(NULL);
}

static void test_remove_head_middle_tail_missing(void) {
    node_t *head = build(5);
    if (!check(head != NULL, __LINE__)) return;
    check(list_remove_first(&head, 1), __LINE__); /* head */
    check_eq((uintmax_t)head->value, 2, __LINE__);
    check(list_remove_first(&head, 4), __LINE__); /* middle */
    check(list_remove_first(&head, 5), __LINE__); /* tail */
    check(!list_remove_first(&head, 42), __LINE__);
    check_eq((uintmax_t)list_length(head), 2, __LINE__);
    check_eq((uintmax_t)head->value, 2, __LINE__);
    check_eq((uintmax_t)head->next->value, 3, __LINE__);
    list_free(head);
}

static void test_remove_until_empty(void) {
    node_t *head = build(3);
    if (!check(head != NULL, __LINE__)) return;
    check(list_remove_first(&head, 2), __LINE__);
    check(list_remove_first(&head, 1), __LINE__);
    check(list_remove_first(&head, 3), __LINE__);
    check(head == NULL, __LINE__);
    check(!list_remove_first(&head, 3), __LINE__);
}

int main(void) {
    run("free whole list", test_free_whole_list);
    run("remove head middle tail missing", test_remove_head_middle_tail_missing);
    run("remove until empty", test_remove_until_empty);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
