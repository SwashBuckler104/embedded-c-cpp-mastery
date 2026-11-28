#include "api.h"
#include "emb_test.h"

static task_t s_tasks[4] = {
    {1, 3, {NULL}, "idle"}, {2, 7, {NULL}, "ctrl"}, {3, 5, {NULL}, "comms"}, {4, 7, {NULL}, "log"}};

static list_node_t *build(void) {
    for (int i = 0; i < 3; i++) {
        s_tasks[i].node.next = &s_tasks[i + 1].node;
    }
    s_tasks[3].node.next = NULL;
    return &s_tasks[0].node;
}

TEST(round_trip) {
    CHECK_EQ_PTR(task_from_node(&s_tasks[2].node), &s_tasks[2]);
    CHECK(task_from_node(NULL) == NULL);
    CHECK_STR(task_from_node(&s_tasks[1].node)->name, "ctrl");
}

TEST(walk_list) {
    list_node_t *head = build();
    CHECK_EQ(count_at_least(head, 5), 3);
    CHECK_EQ(count_at_least(head, 8), 0);
    CHECK_EQ(count_at_least(NULL, 0), 0);
    CHECK_EQ_PTR(highest_priority(head), &s_tasks[1]); /* first of the two 7s */
    CHECK(highest_priority(NULL) == NULL);
}
