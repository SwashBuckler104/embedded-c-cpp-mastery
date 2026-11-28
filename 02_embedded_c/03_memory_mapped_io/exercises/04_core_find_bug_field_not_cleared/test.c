#include "api.h"
#include "emb_test.h"

TEST(mode_can_go_down) {
    drv_regs_t d = {DRV_CR_ENABLE_Msk};
    drv_set_mode(&d, 3);
    CHECK_EQ(d.CR & DRV_CR_MODE_Msk, 3);
    drv_set_mode(&d, 1);
    CHECK_EQ(d.CR & DRV_CR_MODE_Msk, 1);
    drv_set_mode(&d, 0);
    CHECK_EQ(d.CR & DRV_CR_MODE_Msk, 0);
    CHECK(d.CR & DRV_CR_ENABLE_Msk); /* other fields untouched */
}

TEST(current_limit_can_be_lowered) {
    drv_regs_t d = {0};
    drv_set_current(&d, 15);
    drv_set_current(&d, 4);
    CHECK_EQ((d.CR & DRV_CR_CURRENT_Msk) >> DRV_CR_CURRENT_Pos, 4);
}

TEST(out_of_range_values_dont_spill) {
    drv_regs_t d = {0};
    drv_set_mode(&d, 2);
    drv_set_current(&d, 0x1F); /* bit 4 of the value would hit ENABLE */
    CHECK_EQ(d.CR & DRV_CR_ENABLE_Msk, 0);
    CHECK_EQ(d.CR & DRV_CR_MODE_Msk, 2);
    drv_set_mode(&d, 7); /* bit 2 of the value would hit reserved bit 2 */
    CHECK_EQ(d.CR & 0x4u, 0);
}
