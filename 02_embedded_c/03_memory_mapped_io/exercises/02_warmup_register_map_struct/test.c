#include <stddef.h>

#include "adc_regs.h"
#include "emb_test.h"

TEST(offsets_match_the_datasheet) {
    CHECK_EQ(offsetof(adc_regs_t, SR), 0x00);
    CHECK_EQ(offsetof(adc_regs_t, CR1), 0x04);
    CHECK_EQ(offsetof(adc_regs_t, CR2), 0x08);
    CHECK_EQ(offsetof(adc_regs_t, SMPR), 0x0C);
    CHECK_EQ(offsetof(adc_regs_t, HTR), 0x20);
    CHECK_EQ(offsetof(adc_regs_t, LTR), 0x24);
    CHECK_EQ(offsetof(adc_regs_t, SQR), 0x28);
    CHECK_EQ(offsetof(adc_regs_t, DR), 0x4C);
    CHECK_EQ(sizeof(adc_regs_t), 0x50);
    CHECK_EQ(sizeof(((adc_regs_t *)0)->HTR), 2);
}
