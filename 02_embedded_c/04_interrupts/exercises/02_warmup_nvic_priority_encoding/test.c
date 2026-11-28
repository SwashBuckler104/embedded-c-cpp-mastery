#include "api.h"
#include "emb_test.h"

TEST(all_preemption_with_four_bits) {
    /* PRIGROUP 3 on a 4-bit device: 4 preemption bits, 0 sub bits (FreeRTOS's requirement). */
    CHECK_EQ(nvic_encode(3, 5, 0, 4), 5);
    CHECK_EQ(nvic_encode(3, 15, 3, 4), 15); /* sub ignored: no sub bits */
    CHECK_EQ(nvic_encode(0, 9, 0, 4), 9);   /* PRIGROUP 0..3 all give 4/0 on 4 bits */
}

TEST(split_groups) {
    CHECK_EQ(nvic_encode(5, 2, 1, 4), (2u << 2) | 1u); /* 2 pre bits, 2 sub bits */
    CHECK_EQ(nvic_encode(6, 1, 5, 4), (1u << 3) | 5u); /* 1 pre bit, 3 sub bits */
    CHECK_EQ(nvic_encode(7, 3, 9, 4), 9);              /* 0 pre bits, 4 sub bits */
    CHECK_EQ(nvic_encode(5, 7, 7, 4), (3u << 2) | 3u); /* oversized values masked */
    CHECK_EQ(nvic_encode(5, 3, 1, 3), (3u << 1) | 1u); /* 3-bit device: 2 pre, 1 sub */
}

TEST(decode_inverts_encode) {
    for (uint32_t g = 0; g < 8; g++) {
        for (uint32_t pre = 0; pre < 16; pre++) {
            for (uint32_t sub = 0; sub < 16; sub++) {
                uint32_t p = nvic_encode(g, pre, sub, 4);
                uint32_t dp = 99, ds = 99;
                nvic_decode(p, g, 4, &dp, &ds);
                CHECK_EQ(nvic_encode(g, dp, ds, 4), p);
            }
        }
    }
    uint32_t pre = 0, sub = 0;
    nvic_decode((2u << 2) | 1u, 5, 4, &pre, &sub);
    CHECK_EQ(pre, 2);
    CHECK_EQ(sub, 1);
}

TEST(ipr_byte_uses_the_top_bits) {
    CHECK_EQ(nvic_ipr_byte(5, 4), 0x50);
    CHECK_EQ(nvic_ipr_byte(15, 4), 0xF0);
    CHECK_EQ(nvic_ipr_byte(5, 3), 0xA0);
    CHECK_EQ(nvic_ipr_byte(1, 8), 0x01);
}
