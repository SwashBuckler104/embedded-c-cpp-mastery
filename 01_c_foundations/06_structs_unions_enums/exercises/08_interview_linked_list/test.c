#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(insert_sorted_including_head_and_duplicates) {
    node_t n[6] = {{5, NULL}, {1, NULL}, {9, NULL}, {5, NULL}, {0, NULL}, {7, NULL}};
    node_t *head = NULL;
    for (int i = 0; i < 6; i++) {
        list_insert_sorted(&head, &n[i]);
    }
    CHECK_STR(keys(head), "0,1,5,5,7,9");
    /* stable: the first 5 inserted comes first */
    node_t *first5 = head->next->next;
    CHECK(first5 == &n[0]);
    CHECK(first5->next == &n[3]);
}

TEST(remove_head_middle_tail_and_missing) {
    node_t n[4] = {{1, NULL}, {2, NULL}, {3, NULL}, {4, NULL}};
    node_t *head = NULL;
    for (int i = 0; i < 4; i++) {
        list_insert_sorted(&head, &n[i]);
    }
    CHECK(list_remove_key(&head, 1) == &n[0]);
    CHECK_STR(keys(head), "2,3,4");
    CHECK(list_remove_key(&head, 3) == &n[2]);
    CHECK_STR(keys(head), "2,4");
    CHECK(list_remove_key(&head, 4) == &n[3]);
    CHECK_STR(keys(head), "2");
    CHECK(list_remove_key(&head, 42) == NULL);
    CHECK(list_remove_key(&head, 2) == &n[1]);
    CHECK(head == NULL);
    CHECK(list_remove_key(&head, 2) == NULL);
}

TEST(reverse) {
    node_t n[3] = {{1, NULL}, {2, NULL}, {3, NULL}};
    node_t *head = NULL;
    list_reverse(&head);
    CHECK(head == NULL);
    for (int i = 0; i < 3; i++) {
        list_insert_sorted(&head, &n[i]);
    }
    list_reverse(&head);
    CHECK_STR(keys(head), "3,2,1");
    list_reverse(&head);
    CHECK_STR(keys(head), "1,2,3");
}

TEST(middle) {
    node_t n[5] = {{1, NULL}, {2, NULL}, {3, NULL}, {4, NULL}, {5, NULL}};
    CHECK(list_middle(NULL) == NULL);
    node_t *head = NULL;
    list_insert_sorted(&head, &n[0]);
    CHECK(list_middle(head) == &n[0]);
    list_insert_sorted(&head, &n[1]);
    CHECK(list_middle(head) == &n[1]); /* second of two */
    list_insert_sorted(&head, &n[2]);
    CHECK(list_middle(head) == &n[1]);
    list_insert_sorted(&head, &n[3]);
    list_insert_sorted(&head, &n[4]);
    CHECK(list_middle(head) == &n[2]);
}
