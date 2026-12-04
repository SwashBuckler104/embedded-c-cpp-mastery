/*
 * two_tasks_priorities.c - create FreeRTOS tasks with static memory, run them, stop them
 *
 * A FreeRTOS task is a function that never returns, with its own stack and a priority. The
 * scheduler is fixed-priority preemptive: the highest-priority task that is READY always
 * runs. A task stops being ready by blocking (a delay, waiting on a queue, ...), and that
 * is the only thing that lets lower-priority tasks run at all. xTaskDelayUntil blocks until
 * a fixed tick, so each task runs on an exact grid.
 *
 *   prio 4  sup   X...................................................X  ends the run
 *   prio 3  fast  X.X.X.X.X.X.X.X.X.X.X.X ...   every 2 ticks
 *   prio 2  slow  X.........X.........X   ...   every 10 ticks
 *
 * This runs on the FreeRTOS POSIX port: each task is a pthread, but only one runs at a time
 * and the kernel picks which, as on a microcontroller. 1 tick = 1 ms. host_end_scheduler()
 * (from the course's FreeRTOSConfig.h) stops the kernel so main() can print the results.
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include two_tasks_priorities.c ../../freertos/build/libfreertos.a -pthread -o two_tasks_priorities && ./two_tasks_priorities
 */
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

/* Static allocation: the task control block (TCB) and the stack are ordinary arrays. */
static StaticTask_t s_tcb_fast, s_tcb_slow, s_tcb_sup;
static StackType_t s_stack_fast[configMINIMAL_STACK_SIZE];
static StackType_t s_stack_slow[configMINIMAL_STACK_SIZE];
static StackType_t s_stack_sup[configMINIMAL_STACK_SIZE];

static volatile uint32_t s_fast_runs, s_slow_runs;

static void fast_task(void *arg) {
    (void)arg;
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        s_fast_runs++;
        xTaskDelayUntil(&wake, 2); /* Blocked until tick wake + 2: lower priorities run */
    }
}

static void slow_task(void *arg) {
    (void)arg;
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        s_slow_runs++;
        xTaskDelayUntil(&wake, 10); /* fixed grid: see delay_vs_delay_until.c */
    }
}

/* Highest priority: it sleeps 100 ticks, then wakes before anyone else and stops the run. */
static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(100);
    host_end_scheduler();
}

int main(void) {
    printf("--- 1. Three tasks, three priorities ---\n");
    xTaskCreateStatic(fast_task, "fast", configMINIMAL_STACK_SIZE, NULL, 3, s_stack_fast,
                      &s_tcb_fast);
    xTaskCreateStatic(slow_task, "slow", configMINIMAL_STACK_SIZE, NULL, 2, s_stack_slow,
                      &s_tcb_slow);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack_sup,
                      &s_tcb_sup);
    printf("created fast (prio 3), slow (prio 2), sup (prio 4); starting the scheduler\n");
    vTaskStartScheduler(); /* returns only after host_end_scheduler() */

    printf("\n--- 2. Each task ran at its own rate for 100 ticks ---\n");
    const uint32_t fast = s_fast_runs;
    const uint32_t slow = s_slow_runs;
    printf("fast ran %u times  (ticks 0, 2, 4, ... 98)\n", fast);
    printf("slow ran %u times  (ticks 0, 10, 20, ... 90)\n", slow);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Three tasks, three priorities ---
 *   created fast (prio 3), slow (prio 2), sup (prio 4); starting the scheduler
 *
 *   --- 2. Each task ran at its own rate for 100 ticks ---
 *   fast ran 50 times  (ticks 0, 2, 4, ... 98)
 *   slow ran 10 times  (ticks 0, 10, 20, ... 90)
 */
