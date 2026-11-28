#include "api.h"
#include "emb_test.h"

TEST(known_aliases) {
    uint32_t a = 0;
    CHECK(bitband_alias(0x20000300u, 2, &a));
    CHECK_EQ(a, 0x22006008u);
    CHECK(bitband_alias(0x40020014u, 5, &a)); /* GPIOA ODR bit 5 on an STM32F4 */
    CHECK_EQ(a, 0x42400294u);
    CHECK(bitband_alias(0x20000000u, 15, &a)); /* byte 1, bit 7 */
    CHECK_EQ(a, 0x2200003Cu);
    CHECK(bitband_alias(0x200FFFFCu, 31, &a)); /* the very last bit of SRAM's region */
    CHECK_EQ(a, 0x23FFFFFCu);
}

TEST(rejects_bad_inputs) {
    uint32_t a = 0x12345678u;
    CHECK(!bitband_alias(0x20000002u, 0, &a));  /* unaligned */
    CHECK(!bitband_alias(0x20000000u, 32, &a)); /* bit out of range */
    CHECK(!bitband_alias(0x20100000u, 0, &a));  /* just past the region */
    CHECK(!bitband_alias(0x08000000u, 0, &a));  /* flash: no bit-banding */
    CHECK(!bitband_alias(0x1FFFFFFCu, 0, &a));  /* just below */
    CHECK_EQ(a, 0x12345678u);
}

TEST(round_trip) {
    const uint32_t words[] = {0x20000000u, 0x20000300u, 0x2001FFF0u, 0x40000000u, 0x40021018u};
    for (unsigned w = 0; w < 5; w++) {
        for (unsigned b = 0; b < 32; b++) {
            uint32_t alias = 0, back = 0;
            unsigned bit = 99;
            REQUIRE(bitband_alias(words[w], b, &alias));
            REQUIRE(bitband_target(alias, &back, &bit));
            CHECK_EQ(back, words[w]);
            CHECK_EQ(bit, b);
        }
    }
    uint32_t wa;
    unsigned bit;
    CHECK(!bitband_target(0x24000000u, &wa, &bit));
    CHECK(!bitband_target(0x22000002u, &wa, &bit));
    CHECK(!bitband_target(0x20000000u, &wa, &bit));
}
