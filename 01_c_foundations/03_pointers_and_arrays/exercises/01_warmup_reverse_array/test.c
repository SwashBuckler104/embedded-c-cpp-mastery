#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(reverse_even_length) {
    int32_t a[] = {1, 2, 3, 4};
    const int32_t want[] = {4, 3, 2, 1};
    reverse_i32(a, 4);
    CHECK_MEM(a, want, sizeof a);
}

TEST(reverse_odd_length) {
    int32_t a[] = {-5, 0, 7, 9, 11};
    const int32_t want[] = {11, 9, 7, 0, -5};
    reverse_i32(a, 5);
    CHECK_MEM(a, want, sizeof a);
}

TEST(reverse_edge_cases) {
    reverse_i32(NULL, 0); /* must not touch memory */
    int32_t one[] = {42};
    reverse_i32(one, 1);
    CHECK_EQ(one[0], 42);
}

TEST(reverse_only_first_n) {
    int32_t a[] = {1, 2, 3, 99};
    reverse_i32(a, 3);
    CHECK_EQ(a[0], 3);
    CHECK_EQ(a[2], 1);
    CHECK_EQ(a[3], 99); /* untouched */
}

TEST(reverse_twice_is_identity) {
    int32_t a[64];
    int32_t orig[64];
    for (int32_t i = 0; i < 64; i++) {
        a[i] = i * 7 - 100;
    }
    memcpy(orig, a, sizeof a);
    reverse_i32(a, 64);
    CHECK_EQ(a[0], orig[63]);
    reverse_i32(a, 64);
    CHECK_MEM(a, orig, sizeof a);
}
