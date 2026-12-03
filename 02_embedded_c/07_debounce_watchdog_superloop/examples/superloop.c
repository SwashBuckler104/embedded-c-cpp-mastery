/*
 * superloop.c - one loop that runs each job when it is due: the simplest architecture
 *
 * Initialise, then loop forever, running each job when its time has come. Time comes from a tick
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
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g superloop.c -o superloop && ./superloop
 */
#include <stdint.h>
#include <stdio.h>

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

int main(void) {
    printf("--- 1. The rates hold across the 32-bit tick wrap ---\n");
    uint32_t start = 0xFFFFFF00u; /* 256 ms before the counter wraps to 0 */
    job_t jobs[3] = {{2, start, 0}, {4, start, 0}, {100, start, 0}};
    for (uint32_t t = 1; t <= 1000; t++) {
        loop_pass(jobs, 3, start + t);
    }
    printf("in 1000 ms: the 2 ms job ran %u times, the 4 ms job %u, the 100 ms job %u\n",
           (unsigned)jobs[0].runs, (unsigned)jobs[1].runs, (unsigned)jobs[2].runs);

    printf("\n--- 2. A late pass catches up instead of drifting ---\n");
    job_t j = {10, 0, 0};
    loop_pass(&j, 1, 10); /* on time */
    loop_pass(&j, 1, 27); /* 7 ms late: runs once, next due at 30, not 37 */
    loop_pass(&j, 1, 30);
    printf("runs = %u, last = %u   (still on the 10 ms grid)\n", (unsigned)j.runs,
           (unsigned)j.last);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The rates hold across the 32-bit tick wrap ---
 *   in 1000 ms: the 2 ms job ran 500 times, the 4 ms job 250, the 100 ms job 10
 *
 *   --- 2. A late pass catches up instead of drifting ---
 *   runs = 3, last = 30   (still on the 10 ms grid)
 */
