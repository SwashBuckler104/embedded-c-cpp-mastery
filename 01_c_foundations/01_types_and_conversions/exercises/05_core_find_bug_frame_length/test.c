#include "api.h"
#include "emb_test.h"

TEST(normal_frames) {
    size_t n = 999;
    CHECK(payload_length(4, &n));
    CHECK_EQ(n, 0); /* header only */
    CHECK(payload_length(20, &n));
    CHECK_EQ(n, 16);
    CHECK(payload_length(4 + 256, &n));
    CHECK_EQ(n, 256);
}

TEST(too_long_rejected) {
    size_t n = 999;
    CHECK(!payload_length(4 + 257, &n));
    CHECK(!payload_length(UINT16_MAX, &n));
    CHECK_EQ(n, 999);
}

TEST(shorter_than_header_rejected) {
    size_t n = 999;
    CHECK(!payload_length(0, &n));
    CHECK(!payload_length(2, &n));
    CHECK(!payload_length(3, &n));
    CHECK_EQ(n, 999);
}
