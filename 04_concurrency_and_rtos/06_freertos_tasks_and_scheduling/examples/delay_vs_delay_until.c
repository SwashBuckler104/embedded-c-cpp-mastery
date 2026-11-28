/*
 * delay_vs_delay_until.c - the two ways to make a task periodic:
 *
 *   vTaskDelay(P):            sleep P ticks from NOW. The period becomes
 *                             P + (time spent working), and the error
 *                             accumulates: the loop drifts.
 *   xTaskDelayUntil(&t, P):   wake at t + P, t + 2P, ... measured from a
 *                             fixed reference. Work time is absorbed; no drift.
 *
 * Both tasks below "work" for 3 ticks (busy-waiting on the tick count) and
 * want a 10-tick period.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "emb_test.h"
#include "task.h"

enum { PERIOD = 10, WORK = 3, CYCLES = 8 };

static StaticTask_t s_tcb[3];
static StackType_t s_stack[3][configMINIMAL_STACK_SIZE];
static TickType_t s_wake_delay[CYCLES];
static TickType_t s_grid_until[CYCLES]; /* the kernel's reference time after each delay */

static void busy_for(TickType_t ticks) {
    const TickType_t start = xTaskGetTickCount();
    while ((TickType_t)(xTaskGetTickCount() - start) < ticks) {
        /* simulated work that consumes CPU time */
    }
}

static void drifting_task(void *arg) {
    (void)arg;
    for (int i = 0; i < CYCLES; i++) {
        s_wake_delay[i] = xTaskGetTickCount();
        busy_for(WORK);
        vTaskDelay(PERIOD); /* relative: period becomes PERIOD + WORK */
    }
    vTaskSuspend(NULL);
}

static void periodic_task(void *arg) {
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (int i = 0; i < CYCLES; i++) {
        busy_for(WORK);
        xTaskDelayUntil(&last, PERIOD); /* absolute: last += PERIOD each cycle */
        s_grid_until[i] = last;         /* the wake-up time the kernel scheduled */
    }
    vTaskSuspend(NULL);
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(PERIOD * (CYCLES + 4));
    vTaskEndScheduler();
}

TEST(delay_until_keeps_the_period) {
    xTaskCreateStatic(drifting_task, "drift", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0],
                      &s_tcb[0]);
    xTaskCreateStatic(periodic_task, "period", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[1],
                      &s_tcb[1]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[2], &s_tcb[2]);
    vTaskStartScheduler();
    /* Absolute delays: the scheduled wake-ups form an exact PERIOD grid, however
     * long each cycle's work took (as long as it fit in the period). */
    for (int i = 1; i < CYCLES; i++) {
        CHECK_EQ(s_grid_until[i] - s_grid_until[i - 1], PERIOD);
    }
    /* Relative delays: at least PERIOD + WORK between wake-ups: drift. */
    for (int i = 1; i < CYCLES; i++) {
        CHECK(s_wake_delay[i] - s_wake_delay[i - 1] >= PERIOD + WORK);
    }
}
