#include "api.h"
#include "emb_test.h"

TEST(adc_to_mv_rounds_and_clamps) {
    CHECK_EQ(adc_to_mv(0, 3300), 0);
    CHECK_EQ(adc_to_mv(4095, 3300), 3300);
    CHECK_EQ(adc_to_mv(2048, 3300), 1650); /* 1650.40 */
    CHECK_EQ(adc_to_mv(1, 3300), 1);       /* 0.806 rounds up */
    CHECK_EQ(adc_to_mv(4095, 65535), 65535);
    CHECK_EQ(adc_to_mv(5000, 3300), 3300); /* out of range clamps */
}

TEST(checksum8_wraps) {
    const uint8_t d[] = {0xFF, 0x02, 0x10};
    CHECK_EQ(checksum8(d, 3), 0x11);
    CHECK_EQ(checksum8(d, 0), 0);
    uint8_t big[1000];
    for (int i = 0; i < 1000; i++) {
        big[i] = 0xFF;
    }
    CHECK_EQ(checksum8(big, 1000), (1000u * 255u) & 0xFFu);
}

TEST(q15_mul_rounds_and_saturates) {
    CHECK_EQ(q15_mul(16384, 16384), 8192);           /* 0.5 * 0.5 = 0.25 */
    CHECK_EQ(q15_mul(-16384, 16384), (int16_t)-8192);
    CHECK_EQ(q15_mul(32767, 32767), 32766);
    CHECK_EQ(q15_mul(-32768, 32767), (int16_t)-32767);
    CHECK_EQ(q15_mul(-32768, -32768), 32767);        /* +1.0 saturates */
    CHECK_EQ(q15_mul(3, 16384), 2);                  /* 1.5 rounds up */
    CHECK_EQ(q15_mul(0, -32768), 0);
}

TEST(ms_to_ticks_ceiling_and_saturation) {
    CHECK_EQ(ms_to_ticks(10, 1000), 10);
    CHECK_EQ(ms_to_ticks(1, 100), 1);   /* 0.1 tick rounds up to 1 */
    CHECK_EQ(ms_to_ticks(25, 100), 3);  /* 2.5 -> 3 */
    CHECK_EQ(ms_to_ticks(0, 1000), 0);
    CHECK_EQ(ms_to_ticks(UINT32_MAX, 1000), UINT32_MAX);
    CHECK_EQ(ms_to_ticks(UINT32_MAX, 32768), UINT32_MAX);
    CHECK_EQ(ms_to_ticks(4000000, 1000), 4000000);
}
