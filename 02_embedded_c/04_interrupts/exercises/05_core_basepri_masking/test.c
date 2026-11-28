#include "api.h"
#include "emb_test.h"

TEST(priority_bytes) {
    CHECK_EQ(prio_byte(5, 4), 0x50);
    CHECK_EQ(prio_byte(0, 4), 0x00);
    CHECK_EQ(prio_byte(15, 4), 0xF0);
    CHECK_EQ(prio_byte(3, 3), 0x60);
}

TEST(basepri_zero_masks_nothing) {
    core_mask_t c = {0, 0};
    for (unsigned lvl = 0; lvl < 16; lvl++) {
        CHECK(!irq_is_masked(&c, prio_byte(lvl, 4)));
    }
}

TEST(basepri_masks_at_and_below_the_threshold_priority) {
    core_mask_t c = {0, 0};
    basepri_raise(&c, prio_byte(5, 4)); /* like configMAX_SYSCALL_INTERRUPT_PRIORITY = 5 */
    CHECK(!irq_is_masked(&c, prio_byte(0, 4))); /* urgent ISRs keep running */
    CHECK(!irq_is_masked(&c, prio_byte(4, 4)));
    CHECK(irq_is_masked(&c, prio_byte(5, 4)));
    CHECK(irq_is_masked(&c, prio_byte(15, 4)));
}

TEST(primask_masks_everything) {
    core_mask_t c = {0, 1};
    CHECK(irq_is_masked(&c, prio_byte(0, 4)));
}

TEST(nested_raise_never_weakens_masking) {
    core_mask_t c = {0, 0};
    uint8_t outer = basepri_raise(&c, prio_byte(5, 4));
    uint8_t inner = basepri_raise(&c, prio_byte(8, 4)); /* would unmask 5..7: ignored */
    CHECK_EQ(c.basepri, prio_byte(5, 4));
    CHECK(irq_is_masked(&c, prio_byte(6, 4)));
    uint8_t inner2 = basepri_raise(&c, prio_byte(2, 4)); /* stricter: applied */
    CHECK_EQ(c.basepri, prio_byte(2, 4));
    basepri_restore(&c, inner2);
    basepri_restore(&c, inner);
    CHECK_EQ(c.basepri, prio_byte(5, 4));
    basepri_restore(&c, outer);
    CHECK_EQ(c.basepri, 0);
    CHECK_EQ(basepri_raise(&c, 0), 0); /* writing 0 through BASEPRI_MAX does nothing */
    CHECK_EQ(c.basepri, 0);
}
