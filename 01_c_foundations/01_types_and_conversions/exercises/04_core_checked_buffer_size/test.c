#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(normal_sizes) {
    size_t n = 0;
    CHECK(buffer_bytes(100, 16, 64, &n));
    CHECK_EQ(n, 1664);
    CHECK(buffer_bytes(0, 16, 64, &n));
    CHECK_EQ(n, 64);
    CHECK(buffer_bytes(SIZE_MAX, 0, 8, &n));
    CHECK_EQ(n, 8);
}

TEST(exact_limits_fit) {
    size_t n = 0;
    CHECK(buffer_bytes(SIZE_MAX, 1, 0, &n));
    CHECK_EQ(n, SIZE_MAX);
    CHECK(buffer_bytes(SIZE_MAX / 2, 2, 1, &n));
    CHECK_EQ(n, SIZE_MAX); /* (2^64-1)/2*2 + 1 == 2^64-1 */
    CHECK(buffer_bytes(0, 0, SIZE_MAX, &n));
    CHECK_EQ(n, SIZE_MAX);
}

TEST(multiply_overflow_rejected) {
    size_t n = 1234;
    CHECK(!buffer_bytes(SIZE_MAX / 2 + 1, 2, 0, &n)); /* product is exactly 2^64 -> wraps to 0 */
    CHECK(!buffer_bytes((size_t)1 << 33, (size_t)1 << 31, 16, &n));
    CHECK_EQ(n, 1234); /* untouched on failure */
}

TEST(add_overflow_rejected) {
    size_t n = 1234;
    CHECK(!buffer_bytes(SIZE_MAX, 1, 1, &n));
    CHECK(!buffer_bytes(1, SIZE_MAX - 10, 11, &n));
    CHECK_EQ(n, 1234);
}
