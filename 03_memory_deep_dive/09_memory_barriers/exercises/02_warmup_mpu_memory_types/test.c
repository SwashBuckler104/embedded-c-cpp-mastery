#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(encoding) {
    CHECK_EQ(mpu_type_bits(MEM_STRONGLY_ORDERED, false), 0x00000000u);
    CHECK_EQ(mpu_type_bits(MEM_STRONGLY_ORDERED, true), 0x00000000u); /* S ignored */
    CHECK_EQ(mpu_type_bits(MEM_DEVICE, true), 0x00010000u);
    CHECK_EQ(mpu_type_bits(MEM_NORMAL_WT, false), 0x00020000u);
    CHECK_EQ(mpu_type_bits(MEM_NORMAL_WB, true), 0x00070000u);
    CHECK_EQ(mpu_type_bits(MEM_NORMAL_NONCACHEABLE, false), 0x00080000u);
    CHECK_EQ(mpu_type_bits(MEM_NORMAL_NONCACHEABLE, true), 0x000C0000u);
    CHECK_EQ(mpu_type_bits(MEM_NORMAL_WBWA, false), 0x000B0000u);
}

TEST(decoding_round_trips) {
    for (int t = MEM_STRONGLY_ORDERED; t <= MEM_NORMAL_WBWA; t++) {
        for (int s = 0; s <= 1; s++) {
            mem_type_t got = MEM_DEVICE;
            bool sh = false;
            const uint32_t rasr = 0x13000019u | mpu_type_bits((mem_type_t)t, s != 0);
            REQUIRE(mpu_decode_type(rasr, &got, &sh));
            CHECK_EQ(got, (mem_type_t)t);
            CHECK_EQ(sh, (t <= MEM_DEVICE) ? true : (s != 0));
        }
    }
}

TEST(unknown_combinations) {
    mem_type_t t;
    bool sh;
    CHECK(!mpu_decode_type(1u << 17 | 1u << 16 | 3u << 19, &t, &sh)); /* TEX 011 */
    CHECK(!mpu_decode_type(1u << 16 | 1u << 19, &t, &sh));           /* TEX 001, C 0, B 1 */
}
