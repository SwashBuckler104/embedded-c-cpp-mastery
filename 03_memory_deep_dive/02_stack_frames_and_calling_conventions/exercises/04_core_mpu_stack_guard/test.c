#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(aligned_stack_with_a_32_byte_guard) {
    uint32_t rbar = 0, rasr = 0, lo = 0;
    REQUIRE(mpu_guard(0x20001000u, 0x800u, 32u, 7u, &rbar, &rasr, &lo));
    CHECK_EQ(rbar, 0x20001017u);
    CHECK_EQ(rasr, 0x10000009u);
    CHECK_EQ(lo, 0x20001020u);
    CHECK_EQ(mpu_rasr_size(rasr), 32u);
}

TEST(unaligned_stack_rounds_the_guard_up) {
    uint32_t rbar = 0, rasr = 0, lo = 0;
    REQUIRE(mpu_guard(0x20001010u, 0x1000u, 256u, 0u, &rbar, &rasr, &lo));
    CHECK_EQ(rbar, 0x20001110u);
    CHECK_EQ(rasr, 0x1000000Fu);
    CHECK_EQ(lo, 0x20001200u);
    CHECK_EQ(mpu_rasr_size(rasr), 256u);
    REQUIRE(mpu_guard(0x20000400u, 0x2000u, 1024u, 3u, &rbar, &rasr, &lo));
    CHECK_EQ(rbar, 0x20000413u);
    CHECK_EQ(rasr, 0x10000013u);
    CHECK_EQ(lo, 0x20000800u);
}

TEST(rejections_leave_outputs_alone) {
    uint32_t rbar = 1, rasr = 2, lo = 3;
    CHECK(!mpu_guard(0x20001000u, 0x800u, 48u, 0u, &rbar, &rasr, &lo)); /* not a power of two */
    CHECK(!mpu_guard(0x20001000u, 0x800u, 16u, 0u, &rbar, &rasr, &lo)); /* below the minimum */
    CHECK(!mpu_guard(0x20001000u, 0x800u, 32u, 8u, &rbar, &rasr, &lo)); /* no region 8 */
    CHECK(!mpu_guard(0x20000F00u, 0x100u, 256u, 0u, &rbar, &rasr, &lo)); /* nothing left above */
    CHECK(!mpu_guard(0x20000F10u, 0x1F0u, 256u, 0u, &rbar, &rasr, &lo)); /* aligned base too high */
    CHECK(!mpu_guard(0xFFFFFFC1u, 0x3Eu, 64u, 0u, &rbar, &rasr, &lo));   /* rounding up passes 4 GiB */
    CHECK_EQ(rbar, 1u);
    CHECK_EQ(rasr, 2u);
    CHECK_EQ(lo, 3u);
}

TEST(size_decoding) {
    CHECK_EQ(mpu_rasr_size(4u << 1), 32u);
    CHECK_EQ(mpu_rasr_size(19u << 1), 1048576u); /* 1 MiB */
    CHECK_EQ(mpu_rasr_size(31u << 1), 4294967296ull);
    CHECK_EQ(mpu_rasr_size(3u << 1), 0u);
}
