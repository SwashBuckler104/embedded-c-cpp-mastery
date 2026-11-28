#include "api.h"
#include "emb_test.h"

TEST(find_max_basic) {
    const int16_t s[] = {3, 9, 2, 7};
    CHECK_EQ(find_max(s, s + 4) - s, 1);
}

TEST(find_max_all_negative) {
    const int16_t s[] = {-40, -3, -17, -3};
    const int16_t *m = find_max(s, s + 4);
    CHECK_EQ(m - s, 1); /* first of the two -3 */
    CHECK_EQ(*m, -3);
}

TEST(find_max_empty_returns_end) {
    const int16_t s[] = {1};
    CHECK_EQ_PTR(find_max(s, s), s);
    CHECK_EQ_PTR(find_max(s + 1, s + 1), s + 1);
}

TEST(find_max_at_ends) {
    const int16_t first[] = {INT16_MAX, 0, 1};
    const int16_t last[] = {INT16_MIN, 0, INT16_MAX};
    CHECK_EQ(find_max(first, first + 3) - first, 0);
    CHECK_EQ(find_max(last, last + 3) - last, 2);
}

TEST(find_max_subrange) {
    const int16_t s[] = {100, 1, 5, 2, 100};
    CHECK_EQ(find_max(s + 1, s + 4) - s, 2); /* ignores the 100s outside */
}
