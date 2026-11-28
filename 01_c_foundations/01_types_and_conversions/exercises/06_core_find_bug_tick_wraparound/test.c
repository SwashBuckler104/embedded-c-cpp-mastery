#include "api.h"
#include "emb_test.h"

TEST(no_wrap) {
    CHECK(!timed_out(1000, 1000, 50));
    CHECK(!timed_out(1049, 1000, 50));
    CHECK(timed_out(1050, 1000, 50));
    CHECK(timed_out(5000, 1000, 50));
}

TEST(deadline_wraps_but_now_has_not) {
    /* start near the top: start + timeout wraps to 0x0E. */
    uint32_t start = 0xFFFFFFF0u;
    CHECK(!timed_out(0xFFFFFFF5u, start, 30)); /* 5 ms elapsed */
    CHECK(!timed_out(0xFFFFFFFFu, start, 30)); /* 15 ms */
}

TEST(both_wrap) {
    uint32_t start = 0xFFFFFFF0u;
    CHECK(!timed_out(0x00000005u, start, 30)); /* 21 ms */
    CHECK(timed_out(0x0000000Eu, start, 30));  /* 30 ms */
    CHECK(timed_out(0x00000100u, start, 30));
}

TEST(start_before_wrap_long_timeout) {
    uint32_t start = 0x80000000u;
    CHECK(!timed_out(0xFFFFFFFEu, start, 0x7FFFFFFFu)); /* one tick short */
    CHECK(timed_out(0x7FFFFFFFu, start, 0x7FFFFFFFu));
}

TEST(zero_timeout_is_immediate) { CHECK(timed_out(42, 42, 0)); }
