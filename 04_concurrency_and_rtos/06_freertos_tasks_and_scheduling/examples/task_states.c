/*
 * task_states.c - the states a FreeRTOS task can be in, and how to ask for one
 *
 *               +---------- vTaskSuspend ----------+
 *               v                                  |
 *   Suspended <-+-- vTaskResume --> Ready <--> Running
 *                                     ^            |
 *                                     |            v  vTaskDelay, wait on a queue, ...
 *                                     +------ Blocked  (time or event, maybe a timeout)
 *
 * The scheduler only ever picks from Ready. eTaskGetState() reports a task's state.
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include task_states.c ../../freertos/build/libfreertos.a -pthread -o task_states && ./task_states
 */
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

static StaticTask_t s_tcb[3];
static StackType_t s_stack[3][configMINIMAL_STACK_SIZE];
static TaskHandle_t s_sleeper, s_parked;
static eTaskState s_seen_sleeper, s_seen_parked, s_seen_self;

static const char *state_name(eTaskState s) {
    switch (s) {
    case eRunning: return "Running";
    case eReady: return "Ready";
    case eBlocked: return "Blocked";
    case eSuspended: return "Suspended";
    case eDeleted: return "Deleted";
    default: return "Invalid";
    }
}

static void sleeper(void *arg) {
    (void)arg;
    for (;;) {
        vTaskDelay(1000); /* Blocked, waiting for time */
    }
}

static void parked(void *arg) {
    (void)arg;
    vTaskSuspend(NULL); /* Suspended until someone calls vTaskResume */
    for (;;) {
        vTaskDelay(1);
    }
}

/* Lowest priority: it runs only once the other two have stopped being ready. */
static void observer(void *arg) {
    (void)arg;
    s_seen_sleeper = eTaskGetState(s_sleeper);
    s_seen_parked = eTaskGetState(s_parked);
    s_seen_self = eTaskGetState(xTaskGetCurrentTaskHandle());
    host_end_scheduler();
}

int main(void) {
    printf("--- 1. Ask the kernel what each task is doing ---\n");
    s_sleeper = xTaskCreateStatic(sleeper, "sleep", configMINIMAL_STACK_SIZE, NULL, 2,
                                  s_stack[0], &s_tcb[0]);
    s_parked = xTaskCreateStatic(parked, "park", configMINIMAL_STACK_SIZE, NULL, 2,
                                 s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(observer, "obs", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[2],
                      &s_tcb[2]);
    vTaskStartScheduler();
    printf("sleeper:  %s  (inside vTaskDelay(1000))\n", state_name(s_seen_sleeper));
    printf("parked:   %s  (called vTaskSuspend(NULL))\n", state_name(s_seen_parked));
    printf("observer: %s  (a task asking about itself is the one on the CPU)\n",
           state_name(s_seen_self));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Ask the kernel what each task is doing ---
 *   sleeper:  Blocked  (inside vTaskDelay(1000))
 *   parked:   Suspended  (called vTaskSuspend(NULL))
 *   observer: Running  (a task asking about itself is the one on the CPU)
 */
