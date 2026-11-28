#include "api.h"
#include "emb_test.h"

TEST(elapsed_across_wrap) {
    CHECK(!ticks_elapsed(100, 50, 100));
    CHECK(ticks_elapsed(150, 50, 100));
    CHECK(!ticks_elapsed(0x00000010u, 0xFFFFFFF0u, 0x30u)); /* 0x20 elapsed */
    CHECK(ticks_elapsed(0x00000020u, 0xFFFFFFF0u, 0x30u));  /* exactly 0x30 */
    CHECK(ticks_elapsed(5u, 5u, 0u));
}

TEST(after_across_wrap) {
    CHECK(tick_after(10, 5));
    CHECK(!tick_after(5, 10));
    CHECK(!tick_after(7, 7));
    CHECK(tick_after(0x00000005u, 0xFFFFFFFBu)); /* 10 ticks later, after the wrap */
    CHECK(!tick_after(0xFFFFFFFBu, 0x00000005u));
}

TEST(until_across_wrap) {
    CHECK_EQ(ticks_until(100, 150), 50);
    CHECK_EQ(ticks_until(150, 100), 0);
    CHECK_EQ(ticks_until(0xFFFFFFF0u, 0x00000010u), 0x20);
    CHECK_EQ(ticks_until(0x00000010u, 0xFFFFFFF0u), 0); /* deadline passed before the wrap */
}
