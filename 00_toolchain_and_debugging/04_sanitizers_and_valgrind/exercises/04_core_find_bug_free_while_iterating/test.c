#include "api.h"
#include "emb_test.h"

TEST(prune_none_and_one) {
    track_pool_reset();
    vehicle_t *head = NULL;
    track_add(&head, 1, 1000);
    track_add(&head, 2, 2000);
    track_add(&head, 3, 3000);
    CHECK_EQ(prune_stale(&head, 500), 0);
    CHECK_EQ(prune_stale(&head, 1500), 1);
    CHECK_EQ(track_count(head), 2);
}

TEST(prune_consecutive_stale_nodes) {
    track_pool_reset();
    vehicle_t *head = NULL;
    /* the list is built at the front, so it reads 5 4 3 2 1 */
    track_add(&head, 1, 100);
    track_add(&head, 2, 9000);
    track_add(&head, 3, 200);
    track_add(&head, 4, 300);
    track_add(&head, 5, 400);
    CHECK_EQ(prune_stale(&head, 1000), 4);
    REQUIRE(head != NULL);
    CHECK_EQ(head->id, 2);
    CHECK(head->next == NULL);
}

TEST(prune_everything_and_reuse_the_pool) {
    track_pool_reset();
    vehicle_t *head = NULL;
    for (uint32_t i = 0; i < 8; i++) {
        CHECK(track_add(&head, i, i) != NULL);
    }
    CHECK(track_add(&head, 99, 99) == NULL); /* pool exhausted */
    CHECK_EQ(prune_stale(&head, 100), 8);
    CHECK(head == NULL);
    for (uint32_t i = 0; i < 8; i++) {
        CHECK(track_add(&head, i, 500) != NULL); /* all blocks came back */
    }
    CHECK_EQ(track_count(head), 8);
}
