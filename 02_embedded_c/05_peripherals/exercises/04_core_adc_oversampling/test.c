#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(oversampling_adds_bits) {
    uint16_t s[256];
    for (int i = 0; i < 256; i++) {
        s[i] = 2048;
    }
    CHECK_EQ(adc_oversample(s, 0), 2048);
    CHECK_EQ(adc_oversample(s, 1), 4096);  /* 13-bit result */
    CHECK_EQ(adc_oversample(s, 2), 8192);  /* 14-bit */
    CHECK_EQ(adc_oversample(s, 4), 32768); /* 16-bit */
    /* a signal between two codes: half the samples 1000, half 1001 */
    for (int i = 0; i < 16; i++) {
        s[i] = (uint16_t)(1000 + (i & 1));
    }
    CHECK_EQ(adc_oversample(s, 2), 4002); /* 1000.5 in 14-bit units: 4002 */
    for (int i = 0; i < 256; i++) {
        s[i] = 4095;
    }
    CHECK_EQ(adc_oversample(s, 4), 65520); /* full scale of a 16-bit result, minus 15 */
}

TEST(vdda_from_vrefint) {
    CHECK_EQ(adc_vdda_mv(1655, 1655), 3000);
    CHECK_EQ(adc_vdda_mv(1773, 1655), 2800);
    CHECK_EQ(adc_vdda_mv(1505, 1655), 3299);
    CHECK_EQ(adc_vdda_mv(0, 1655), 0);
}

TEST(counts_to_millivolts) {
    CHECK_EQ(adc_to_mv(0, 12, 3300), 0);
    CHECK_EQ(adc_to_mv(4095, 12, 3300), 3300);
    CHECK_EQ(adc_to_mv(2048, 12, 2800), 1400);
    CHECK_EQ(adc_to_mv(65535, 16, 3000), 3000);
    CHECK_EQ(adc_to_mv(8192, 14, 3300), 1650);
}
