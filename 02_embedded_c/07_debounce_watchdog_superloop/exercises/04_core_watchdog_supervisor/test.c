#include "api.h"
#include "emb_test.h"

static unsigned g_kicks;
void hw_watchdog_kick(void) { g_kicks++; }

TEST(kicks_while_everyone_checks_in) {
    wdg_sup_t s;
    wdg_init(&s);
    g_kicks = 0;
    int ctrl = wdg_register(&s, 10, 0);
    int comms = wdg_register(&s, 100, 0);
    REQUIRE(ctrl >= 0 && comms >= 0 && ctrl != comms);
    for (uint32_t t = 1; t <= 1000; t++) {
        if (t % 4 == 0) {
            wdg_checkin(&s, ctrl, t);
        }
        if (t % 50 == 0) {
            wdg_checkin(&s, comms, t);
        }
        CHECK(wdg_service(&s, t));
    }
    CHECK_EQ(g_kicks, 1000);
    CHECK_EQ(s.culprit, -1);
}

TEST(a_stuck_task_stops_the_kicks_and_is_named) {
    wdg_sup_t s;
    wdg_init(&s);
    g_kicks = 0;
    int ctrl = wdg_register(&s, 10, 0);
    int comms = wdg_register(&s, 100, 0);
    uint32_t t = 0;
    for (t = 1; t <= 300; t++) {
        wdg_checkin(&s, ctrl, t);
        if (t <= 120) {
            wdg_checkin(&s, comms, t); /* comms hangs at t = 120 */
        }
        wdg_service(&s, t);
    }
    CHECK_EQ(s.culprit, comms);
    CHECK_EQ(g_kicks, 220); /* healthy through t = 220 (120 + 100); overdue at 221 */
}

TEST(failure_latches) {
    wdg_sup_t s;
    wdg_init(&s);
    g_kicks = 0;
    int a = wdg_register(&s, 5, 0);
    CHECK(!wdg_service(&s, 6));
    wdg_checkin(&s, a, 7); /* recovered? too late */
    CHECK(!wdg_service(&s, 8));
    CHECK_EQ(g_kicks, 0);
    CHECK_EQ(s.culprit, a);
}

TEST(registration_limits_and_wrap) {
    wdg_sup_t s;
    wdg_init(&s);
    CHECK_EQ(wdg_register(&s, 0, 0), -1);
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        CHECK_EQ(wdg_register(&s, 50, 0xFFFFFFF0u), i);
    }
    CHECK_EQ(wdg_register(&s, 50, 0), -1);
    g_kicks = 0;
    CHECK(wdg_service(&s, 0x00000020u)); /* 48 ms later, across the wrap */
    CHECK(!wdg_service(&s, 0x00000023u)); /* 51 ms: overdue */
}
