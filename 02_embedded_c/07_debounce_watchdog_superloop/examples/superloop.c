/*
 * superloop.c - the simplest firmware architecture: initialise, then loop
 * forever, running each job when its time has come. Time comes from a tick
 * counter incremented by a timer interrupt (the "foreground"); the loop is
 * the "background". All the jobs share one stack and never block.
 *
 *   for (;;) {
 *       uint32_t now = ticks;              // read once per pass
 *       if (now - last_imu  >= 2)   { last_imu  += 2;   imu_update();   }
 *       if (now - last_ctrl >= 4)   { last_ctrl += 4;   control_step(); }
 *       if (now - last_log  >= 100) { last_log  += 100; log_status();   }
 *       watchdog_kick();                   // only if every job is healthy
 *       __WFI();                           // sleep until the next interrupt
 *   }
 *
 * "last += period" (not "last = now") keeps the rate exact even when a pass
 * runs late, and unsigned subtraction keeps it correct across the wrap.
 */
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    uint32_t period, last, runs;
} job_t;

static void loop_pass(job_t *jobs, int n, uint32_t now) {
    for (int i = 0; i < n; i++) {
        if (now - jobs[i].last >= jobs[i].period) {
            jobs[i].last += jobs[i].period;
            jobs[i].runs++;
        }
    }
}

TEST(rates_hold_across_the_tick_wrap) {
    uint32_t start = 0xFFFFFF00u; /* about 256 ms before the 32-bit wrap */
    job_t jobs[3] = {{2, start, 0}, {4, start, 0}, {100, start, 0}};
    for (uint32_t t = 1; t <= 1000; t++) {
        loop_pass(jobs, 3, start + t);
    }
    CHECK_EQ(jobs[0].runs, 500);
    CHECK_EQ(jobs[1].runs, 250);
    CHECK_EQ(jobs[2].runs, 10);
}

TEST(late_passes_catch_up_instead_of_drifting) {
    job_t j = {10, 0, 0};
    loop_pass(&j, 1, 10); /* on time */
    loop_pass(&j, 1, 27); /* 7 ms late: runs once, next due at 30 not 37 */
    loop_pass(&j, 1, 30);
    CHECK_EQ(j.runs, 3);
    CHECK_EQ(j.last, 30);
}
