/* Uses the filter only through filter.h. Writing f->sum here would not
 * compile: "invalid use of incomplete type 'struct filter'". */
#include <stddef.h>

#include "emb_test.h"
#include "filter.h"

TEST(average_over_a_sliding_window) {
    filter_t *f = filter_open(4);
    REQUIRE(f != NULL);
    CHECK_EQ(filter_push(f, 10), 10);
    CHECK_EQ(filter_push(f, 20), 15);
    CHECK_EQ(filter_push(f, 30), 20);
    CHECK_EQ(filter_push(f, 40), 25);
    CHECK_EQ(filter_push(f, 50), 35); /* 10 has dropped out */
    filter_close(f);
}

TEST(instances_are_independent_and_the_pool_is_bounded) {
    filter_t *a = filter_open(2);
    filter_t *b = filter_open(2);
    REQUIRE(a != NULL && b != NULL);
    CHECK(a != b);
    filter_push(a, 100);
    CHECK_EQ(filter_push(b, -6), -6);
    filter_t *c = filter_open(2);
    filter_t *d = filter_open(2);
    CHECK(c != NULL && d != NULL);
    CHECK(filter_open(2) == NULL); /* pool of 4 exhausted: a clear failure, not a heap crash */
    filter_close(c);
    CHECK(filter_open(2) == c); /* a closed slot is reused */
    CHECK(filter_open(0) == NULL);
    CHECK(filter_open(FILTER_MAX_WINDOW + 1u) == NULL);
}
