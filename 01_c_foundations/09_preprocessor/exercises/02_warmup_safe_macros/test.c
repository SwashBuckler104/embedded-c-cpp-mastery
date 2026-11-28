#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"
#include "util.h"

/* The broken stub macros trip -Wparentheses, and the double-evaluating
 * SET_BITS stub trips -Wsequence-point (the compiler pointing straight at that
 * bug). The test must still compile, so the stub fails at run time instead. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#pragma GCC diagnostic ignored "-Wsequence-point"
#if defined(__clang__)
#pragma GCC diagnostic ignored "-Wshift-op-parentheses"
#pragma GCC diagnostic ignored "-Wbitwise-op-parentheses"
#pragma GCC diagnostic ignored "-Wunsequenced"
#endif

TEST(bit) {
    int i = 2;
    CHECK_EQ(BIT(0), 1u);
    CHECK_EQ(BIT(i + 1), 8u);
    CHECK_EQ(~BIT(3) & 0xFFu, 0xF7u);
    CHECK_EQ(BIT(31), 0x80000000u);
    CHECK_EQ(BIT(4) * 2, 32u);
}

TEST(array_len) {
    uint16_t buf[12];
    (void)buf;
    CHECK_EQ(ARRAY_LEN(buf), 12);
    CHECK_EQ(2 * ARRAY_LEN(buf), 24);
    CHECK_EQ(100 / ARRAY_LEN(buf), 8); /* 100 / (24 / 2) */
}

TEST(set_and_clear_are_single_statements) {
    uint32_t regs[2] = {0, 0};
    int idx = 0;
    SET_BITS(regs[idx++], 0x5u); /* reg evaluated once: idx advances by one */
    CHECK_EQ(idx, 1);
    CHECK_EQ(regs[0], 0x5u);
    uint32_t r = 0xFFu;
    bool on = false;
    if (on)
        SET_BITS(r, 0x100u);
    else
        CLEAR_BITS(r, 0x0Fu | 0x30u);
    CHECK_EQ(r, 0xC0u);
}

TEST(is_pow2) {
    CHECK(IS_POW2(1u));
    CHECK(IS_POW2(64u));
    CHECK(!IS_POW2(0u));
    CHECK(!IS_POW2(96u));
    CHECK(IS_POW2(0x80000000u));
}

TEST(round_up) {
    CHECK_EQ(ROUND_UP(0u, 8u), 0u);
    CHECK_EQ(ROUND_UP(1u, 8u), 8u);
    CHECK_EQ(ROUND_UP(8u, 8u), 8u);
    CHECK_EQ(ROUND_UP(13u, 4u) * 2u, 32u);
    CHECK_EQ(ROUND_UP(1u + 1u, 4u), 4u);
}

static uint32_t calls;
static uint32_t next_value(void) {
    calls++;
    return 250u;
}

TEST(clamp_evaluates_once) {
    CHECK_EQ(clamp_u32(5, 10, 20), 10u);
    CHECK_EQ(clamp_u32(25, 10, 20), 20u);
    CHECK_EQ(clamp_u32(15, 10, 20), 15u);
    calls = 0;
    CHECK_EQ(clamp_u32(next_value(), 0, 100), 100u);
    CHECK_EQ(calls, 1u);
}

#pragma GCC diagnostic pop
