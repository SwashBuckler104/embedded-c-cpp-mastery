#include "api.h"
#include "emb_test.h"

/* Fake peripheral: after `s_ticks_until` ticks, the hardware sets s_bits. */
static volatile uint32_t s_status;
static uint32_t s_ticks;
static uint32_t s_ticks_until;
static uint32_t s_bits;

static void fake_tick(void) {
    s_ticks++;
    if (s_ticks == s_ticks_until) {
        s_status |= s_bits;
    }
}

static void arm(uint32_t initial, uint32_t ticks_until, uint32_t bits) {
    s_status = initial;
    s_ticks = 0;
    s_ticks_until = ticks_until;
    s_bits = bits;
}

TEST(already_set_needs_no_tick) {
    arm(0x80, 99, 0);
    CHECK(wait_bits_set(&s_status, 0x80, 10, fake_tick));
    CHECK_EQ(s_ticks, 0);
}

TEST(becomes_set_after_ticks) {
    arm(0, 4, 0x81);
    CHECK(wait_bits_set(&s_status, 0x81, 10, fake_tick));
    CHECK_EQ(s_ticks, 4); /* read 5 succeeded after 4 ticks */
}

TEST(all_bits_required) {
    arm(0x01, 2, 0x00); /* only bit 0 ever set */
    CHECK(!wait_bits_set(&s_status, 0x03, 5, fake_tick));
    CHECK_EQ(s_ticks, 4); /* 5 reads, 4 ticks, none after the last read */
}

TEST(timeout_exact_boundary) {
    arm(0, 3, 0x10); /* set after 3 ticks -> visible on read 4 */
    CHECK(!wait_bits_set(&s_status, 0x10, 3, fake_tick));
    arm(0, 3, 0x10);
    CHECK(wait_bits_set(&s_status, 0x10, 4, fake_tick));
}

TEST(zero_polls_and_zero_mask) {
    arm(0xFF, 1, 0);
    CHECK(!wait_bits_set(&s_status, 0x01, 0, fake_tick));
    CHECK_EQ(s_ticks, 0);
    arm(0, 1, 0);
    CHECK(wait_bits_set(&s_status, 0, 1, fake_tick));
}
