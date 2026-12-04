/*
 * Solution 03 - A drift-free periodic task with deadline-miss detection
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

typedef struct {
    TickType_t period;
    uint32_t cycles;
    TickType_t (*work)(uint32_t cycle);
    TickType_t wake[32];
    uint32_t misses;
    volatile bool done;
} periodic_cfg_t;

/* ===================== SOLUTION ===================== */

void periodic_task(void *pv) {
    periodic_cfg_t *cfg = pv;
    TickType_t last_wake = xTaskGetTickCount(); /* the grid's origin, set once */
    for (uint32_t c = 0; c < cfg->cycles; c++) {
        cfg->wake[c] = xTaskGetTickCount();
        (void)cfg->work(c);
        /* Absolute wake-up on the grid; pdFALSE = the deadline had already passed. */
        if (xTaskDelayUntil(&last_wake, cfg->period) == pdFALSE) {
            cfg->misses++;
        }
    }
    cfg->done = true;
    vTaskSuspend(NULL);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* One scheduler session runs both scenarios in sequence: the scheduler is
 * started once per process, and tasks are created and deleted by a
 * supervisor task. */
static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];

static void busy(TickType_t ticks) {
    const TickType_t t0 = xTaskGetTickCount();
    while ((TickType_t)(xTaskGetTickCount() - t0) < ticks) {
    }
}

static TickType_t steady_work(uint32_t cycle) {
    (void)cycle;
    busy(2);
    return 2;
}

/* period 5: cycles 4, 9, 14, 19 take 7 ticks (overrun), the rest take 1 */
static TickType_t overrun_every_5th(uint32_t cycle) {
    const TickType_t t = (cycle % 5u == 4u) ? 7 : 1;
    busy(t);
    return t;
}

static periodic_cfg_t s_steady;
static periodic_cfg_t s_overrun;

static void run_one(periodic_cfg_t *cfg) {
    const TaskHandle_t h = xTaskCreateStatic(periodic_task, "per", configMINIMAL_STACK_SIZE, cfg,
                                             3, s_stack[0], &s_tcb[0]);
    while (!cfg->done) {
        vTaskDelay(5);
    }
    vTaskDelete(h);
    vTaskDelay(2); /* let the idle task reclaim it before reusing the static buffers */
}

static void supervisor(void *arg) {
    (void)arg;
    run_one(&s_steady);
    run_one(&s_overrun);
    host_end_scheduler();
}

static void test_periodic_grid_and_deadline_misses(void) {
    s_steady = (periodic_cfg_t){.period = 5, .cycles = 20, .work = steady_work};
    s_overrun = (periodic_cfg_t){.period = 5, .cycles = 20, .work = overrun_every_5th};
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();

    if (!check(s_steady.done && s_overrun.done, __LINE__)) return;
    /* The host may delay a wake-up by a tick or two (the POSIX port runs tasks
     * as pthreads), so allow 2 ticks of latency per cycle, never accumulated:
     * drift (vTaskDelay) grows by the work time every cycle and still fails. */
    for (uint32_t c = 1; c < 20; c++) {
        const TickType_t offset = s_steady.wake[c] - s_steady.wake[0];
        check(offset >= c * 5u && offset <= c * 5u + 2u, __LINE__);
    }
    check(s_steady.misses <= 1u, __LINE__);

    /* cycles 4, 9, 14, 19 overran */
    check(s_overrun.misses >= 4u && s_overrun.misses <= 6u, __LINE__);
    /* after each overrun the task catches up and is back on the original grid */
    const TickType_t off12 = s_overrun.wake[12] - s_overrun.wake[0];
    check(off12 >= 60u && off12 <= 62u, __LINE__);
}

int main(void) {
    run("periodic grid and deadline misses", test_periodic_grid_and_deadline_misses);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
