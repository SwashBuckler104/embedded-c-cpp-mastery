#include "api.h"
#include "emb_test.h"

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

TEST(free_whole_list) {
    node_t *head = build(10);
    REQUIRE(head != NULL);
    CHECK_EQ(list_length(head), 10);
    list_free(head);
    list_free(NULL);
}

TEST(remove_head_middle_tail_missing) {
    node_t *head = build(5);
    REQUIRE(head != NULL);
    CHECK(list_remove_first(&head, 1)); /* head */
    CHECK_EQ(head->value, 2);
    CHECK(list_remove_first(&head, 4)); /* middle */
    CHECK(list_remove_first(&head, 5)); /* tail */
    CHECK(!list_remove_first(&head, 42));
    CHECK_EQ(list_length(head), 2);
    CHECK_EQ(head->value, 2);
    CHECK_EQ(head->next->value, 3);
    list_free(head);
}

TEST(remove_until_empty) {
    node_t *head = build(3);
    REQUIRE(head != NULL);
    CHECK(list_remove_first(&head, 2));
    CHECK(list_remove_first(&head, 1));
    CHECK(list_remove_first(&head, 3));
    CHECK(head == NULL);
    CHECK(!list_remove_first(&head, 3));
}
