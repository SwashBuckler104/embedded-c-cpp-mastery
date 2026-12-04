/*
 * delay_vs_delay_until.c - two ways to make a task periodic, and why one of them drifts
 *
 *   vTaskDelay(P)             sleep P ticks counted from NOW. The real period becomes
 *                             P + the time spent working, and the error adds up.
 *   xTaskDelayUntil(&t, P)    wake at t + P, t + 2P, ... from a fixed starting point.
 *                             The work time is absorbed: no drift.
 *
 *   wanted:       |---------|---------|---------|        period 10
 *   DelayUntil:   |WWW------|WWW------|WWW------|        wakes every 10
 *   Delay:        |WWW----------|WWW----------|WWW...    wakes every 13: drifts
 *
 * Both tasks below "work" for 3 ticks (busy-waiting on the tick count) and want a period of
 * 10 ticks.
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include delay_vs_delay_until.c ../../freertos/build/libfreertos.a -pthread -o delay_vs_delay_until && ./delay_vs_delay_until
 */
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

enum { PERIOD = 10, WORK = 3, CYCLES = 8 };

static StaticTask_t s_tcb[3];
static StackType_t s_stack[3][configMINIMAL_STACK_SIZE];
static TickType_t s_drift_wake[CYCLES]; /* when the vTaskDelay task woke up */
static TickType_t s_grid_wake[CYCLES];  /* the wake-up time xTaskDelayUntil scheduled */

static void busy_for(TickType_t ticks) {
    const TickType_t start = xTaskGetTickCount();
    while ((TickType_t)(xTaskGetTickCount() - start) < ticks) {
        /* simulated work that uses the CPU */
    }
}

static void drifting_task(void *arg) {
    (void)arg;
    for (int i = 0; i < CYCLES; i++) {
        s_drift_wake[i] = xTaskGetTickCount();
        busy_for(WORK);
        vTaskDelay(PERIOD); /* relative: the period becomes PERIOD + WORK */
    }
    vTaskSuspend(NULL); /* a task must never return; park it instead */
}

static void periodic_task(void *arg) {
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (int i = 0; i < CYCLES; i++) {
        busy_for(WORK);
        xTaskDelayUntil(&last, PERIOD); /* absolute: last += PERIOD every cycle */
        s_grid_wake[i] = last;
    }
    vTaskSuspend(NULL);
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(PERIOD * (CYCLES + 4) * 2);
    host_end_scheduler();
}

int main(void) {
    xTaskCreateStatic(drifting_task, "drift", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0],
                      &s_tcb[0]);
    xTaskCreateStatic(periodic_task, "period", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[1],
                      &s_tcb[1]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[2],
                      &s_tcb[2]);
    vTaskStartScheduler();

    printf("--- 1. xTaskDelayUntil: wake-ups on an exact grid ---\n");
    printf("gaps:");
    for (int i = 1; i < CYCLES; i++) {
        printf(" %u", (unsigned)(s_grid_wake[i] - s_grid_wake[i - 1]));
    }
    printf("  (always %d, however long the work took)\n", PERIOD);

    printf("\n--- 2. vTaskDelay: each gap is the delay plus the work ---\n");
    int all_long = 1;
    for (int i = 1; i < CYCLES; i++) {
        if (s_drift_wake[i] - s_drift_wake[i - 1] < PERIOD + WORK) {
            all_long = 0;
        }
    }
    printf("every gap at least %d ticks: %s  (the loop falls behind a little each cycle)\n",
           PERIOD + WORK, all_long ? "yes" : "no");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. xTaskDelayUntil: wake-ups on an exact grid ---
 *   gaps: 10 10 10 10 10 10 10  (always 10, however long the work took)
 *
 *   --- 2. vTaskDelay: each gap is the delay plus the work ---
 *   every gap at least 13 ticks: yes  (the loop falls behind a little each cycle)
 */
