#include "api.h"
#include "emb_test.h"

TEST(known_values) {
    CHECK_STR(fault_name(FAULT_NONE), "none");
    CHECK_STR(fault_name(FAULT_OVERCURRENT), "overcurrent");
    CHECK_STR(fault_name(FAULT_OVERTEMP), "overtemp");
    CHECK_STR(fault_name(FAULT_UNDERVOLT), "undervolt");
    CHECK_STR(fault_name(FAULT_ENCODER), "encoder");
    CHECK_STR(fault_name(FAULT_WATCHDOG), "watchdog");
}

TEST(holes_and_out_of_range) {
    CHECK_STR(fault_name((fault_t)4), "unknown");
    CHECK_STR(fault_name((fault_t)6), "unknown");
    CHECK_STR(fault_name(FAULT_COUNT), "unknown");
    CHECK_STR(fault_name((fault_t)200), "unknown");
    CHECK_STR(fault_name((fault_t)-1), "unknown");
}
