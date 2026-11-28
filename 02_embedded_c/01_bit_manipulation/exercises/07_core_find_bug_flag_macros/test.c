#include "api.h"
#include "emb_test.h"

TEST(high_flags) {
    uint32_t s = 0;
    s = fault_raise(s, FAULT_WATCHDOG);
    s = fault_raise(s, FAULT_OVERTEMP);
    CHECK_EQ(s, 0xC0000000u);
    CHECK(fault_active(s, FAULT_WATCHDOG));
    s = fault_clear(s, FAULT_WATCHDOG);
    CHECK_EQ(s, 0x40000000u);
    CHECK(!fault_active(s, FAULT_WATCHDOG));
}

TEST(low_flags) {
    uint32_t s = fault_raise(0, FAULT_UNDERVOLT);
    s = fault_raise(s, FAULT_OVERCURR);
    CHECK_EQ(s, 0x81u);
    CHECK_EQ(fault_clear(s, FAULT_OVERCURR), 0x01u);
}

TEST(summary_is_low_byte_only) {
    CHECK_EQ(fault_summary(0xC0000081u, 0x00), 0x81);
    CHECK_EQ(fault_summary(0xC0000081u, 0x01), 0x80);
    CHECK_EQ(fault_summary(0xFFFFFF00u, 0x00), 0x00); /* high faults are not in the summary */
}
