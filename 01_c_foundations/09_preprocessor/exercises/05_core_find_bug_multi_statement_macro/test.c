#include "api.h"
#include "emb_test.h"

TEST(normal_samples_report_nothing) {
    g_fault_count = 0;
    g_log_count = 0;
    battery_check(15000);
    battery_check(16800);
    CHECK_EQ(g_fault_count, 0);
    CHECK_EQ(g_log_count, 0);
}

TEST(each_fault_counted_once) {
    g_fault_count = 0;
    g_log_count = 0;
    battery_check(13000);
    battery_check(17000);
    battery_check(15000);
    CHECK_EQ(g_fault_count, 2);
    CHECK_EQ(g_log_count, 2);
}
