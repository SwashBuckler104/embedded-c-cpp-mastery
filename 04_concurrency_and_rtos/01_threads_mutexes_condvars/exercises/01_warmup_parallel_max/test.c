#include "api.h"
#include "emb_test.h"

TEST(max_with_various_thread_counts) {
    enum { N = 10007 };
    static int32_t d[N];
    for (int32_t i = 0; i < N; i++) {
        d[i] = (i * 7919) % 20011 - 10000;
    }
    d[N - 1] = 123456; /* max in the last slice's last element */
    for (unsigned t = 1; t <= 16; t++) {
        CHECK_EQ(parallel_max(d, N, t), 123456);
    }
}

TEST(more_threads_than_elements_and_negatives) {
    const int32_t d[3] = {-9, -2, -7};
    CHECK_EQ(parallel_max(d, 3, 8), -2);
    const int32_t one[1] = {INT32_MIN};
    CHECK_EQ(parallel_max(one, 1, 4), INT32_MIN);
}
