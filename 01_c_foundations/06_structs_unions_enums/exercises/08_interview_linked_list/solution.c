/*
 * Solution 08 - Linked list operations with a pointer to a pointer
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct node {
    int32_t key;
    struct node *next;
} node_t;

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

/* Render the keys as "1,2,3" for easy comparison; bounded so a cycle can't hang. */
static const char *keys(const node_t *head) {
    static char buf[128];
    size_t n = 0;
    buf[0] = '\0';
    for (int guard = 0; head != NULL && guard < 20; head = head->next, guard++) {
        n += (size_t)snprintf(buf + n, sizeof buf - n, n ? ",%d" : "%d", (int)head->key);
    }
    return buf;
}

static void test_insert_sorted_including_head_and_duplicates(void) {
    node_t n[6] = {{5, NULL}, {1, NULL}, {9, NULL}, {5, NULL}, {0, NULL}, {7, NULL}};
    node_t *head = NULL;
    for (int i = 0; i < 6; i++) {
        list_insert_sorted(&head, &n[i]);
    }
    check_str(keys(head), "0,1,5,5,7,9", __LINE__);
    /* stable: the first 5 inserted comes first */
    node_t *first5 = head->next->next;
    check(first5 == &n[0], __LINE__);
    check(first5->next == &n[3], __LINE__);
}

static void test_remove_head_middle_tail_and_missing(void) {
    node_t n[4] = {{1, NULL}, {2, NULL}, {3, NULL}, {4, NULL}};
    node_t *head = NULL;
    for (int i = 0; i < 4; i++) {
        list_insert_sorted(&head, &n[i]);
    }
    check(list_remove_key(&head, 1) == &n[0], __LINE__);
    check_str(keys(head), "2,3,4", __LINE__);
    check(list_remove_key(&head, 3) == &n[2], __LINE__);
    check_str(keys(head), "2,4", __LINE__);
    check(list_remove_key(&head, 4) == &n[3], __LINE__);
    check_str(keys(head), "2", __LINE__);
    check(list_remove_key(&head, 42) == NULL, __LINE__);
    check(list_remove_key(&head, 2) == &n[1], __LINE__);
    check(head == NULL, __LINE__);
    check(list_remove_key(&head, 2) == NULL, __LINE__);
}

static void test_reverse(void) {
    node_t n[3] = {{1, NULL}, {2, NULL}, {3, NULL}};
    node_t *head = NULL;
    list_reverse(&head);
    check(head == NULL, __LINE__);
    for (int i = 0; i < 3; i++) {
        list_insert_sorted(&head, &n[i]);
    }
    list_reverse(&head);
    check_str(keys(head), "3,2,1", __LINE__);
    list_reverse(&head);
    check_str(keys(head), "1,2,3", __LINE__);
}

static void test_middle(void) {
    node_t n[5] = {{1, NULL}, {2, NULL}, {3, NULL}, {4, NULL}, {5, NULL}};
    check(list_middle(NULL) == NULL, __LINE__);
    node_t *head = NULL;
    list_insert_sorted(&head, &n[0]);
    check(list_middle(head) == &n[0], __LINE__);
    list_insert_sorted(&head, &n[1]);
    check(list_middle(head) == &n[1], __LINE__); /* second of two */
    list_insert_sorted(&head, &n[2]);
    check(list_middle(head) == &n[1], __LINE__);
    list_insert_sorted(&head, &n[3]);
    list_insert_sorted(&head, &n[4]);
    check(list_middle(head) == &n[2], __LINE__);
}

int main(void) {
    run("insert sorted, head and duplicates", test_insert_sorted_including_head_and_duplicates);
    run("remove head middle tail and missing", test_remove_head_middle_tail_and_missing);
    run("reverse", test_reverse);
    run("middle", test_middle);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
