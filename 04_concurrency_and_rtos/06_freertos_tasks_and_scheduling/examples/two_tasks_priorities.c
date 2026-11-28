/*
 * two_tasks_priorities.c - creating tasks with static memory, running the
 * scheduler, and stopping it again so the test can report.
 *
 * FreeRTOS's scheduler is fixed-priority preemptive: the highest-priority
 * READY task always runs. Equal-priority tasks share the CPU by time slicing
 * (one tick each). A task leaves the Ready state by blocking (vTaskDelay,
 * waiting on a queue, ...), which is what lets lower priorities run at all.
 *
 * On the POSIX port each task is a pthread, but only one runs at a time and
 * the kernel decides which, exactly as on an MCU.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb_fast, s_tcb_slow, s_tcb_sup;
static StackType_t s_stack_fast[configMINIMAL_STACK_SIZE];
static StackType_t s_stack_slow[configMINIMAL_STACK_SIZE];
static StackType_t s_stack_sup[configMINIMAL_STACK_SIZE];

static volatile uint32_t s_fast_runs, s_slow_runs;

static void fast_task(void *arg) {
    (void)arg;
    for (;;) {
        s_fast_runs++;
        vTaskDelay(pdMS_TO_TICKS(2)); /* block 2 ticks: lets lower priorities run */
    }
}

static void slow_task(void *arg) {
    (void)arg;
    for (;;) {
        s_slow_runs++;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(100));
    vTaskEndScheduler(); /* POSIX port: returns control to main */
}

TEST(tasks_run_at_their_rates) {
    xTaskCreateStatic(fast_task, "fast", configMINIMAL_STACK_SIZE, NULL, 3, s_stack_fast,
                      &s_tcb_fast);
    xTaskCreateStatic(slow_task, "slow", configMINIMAL_STACK_SIZE, NULL, 2, s_stack_slow,
                      &s_tcb_slow);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack_sup,
                      &s_tcb_sup);
    vTaskStartScheduler(); /* returns after vTaskEndScheduler() */
    /* ~100 ms: fast ran ~50 times, slow ~10 (host timing is approximate) */
    CHECK(s_fast_runs >= 30 && s_fast_runs <= 70);
    CHECK(s_slow_runs >= 6 && s_slow_runs <= 15);
}
