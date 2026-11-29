#include "api.h"
#include "emb_test.h"

static unsigned g_kicks;
void hw_watchdog_kick(void) { g_kicks++; }

TEST(normal_operation_keeps_the_watchdog_fed) {
    g_kicks = 0;
    for (int ms = 0; ms < 1000; ms++) {
        tick_isr();
        if (ms % 3 == 0) {
            main_loop_iteration();
        }
    }
    CHECK(g_kicks >= 9); /* every 100 ms */
}

TEST(a_hung_main_loop_stops_the_kicks) {
    for (int ms = 0; ms < 300; ms++) { /* healthy for a while */
        tick_isr();
        main_loop_iteration();
    }
    g_kicks = 0;
    for (int ms = 0; ms < 2000; ms++) {
        tick_isr(); /* interrupts keep running; the main loop is stuck */
    }
    CHECK(g_kicks <= 1); /* at most one kick from the last proof of life */
}
