#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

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
    vTaskEndScheduler();
}

TEST(periodic_grid_and_deadline_misses) {
    s_steady = (periodic_cfg_t){.period = 5, .cycles = 20, .work = steady_work};
    s_overrun = (periodic_cfg_t){.period = 5, .cycles = 20, .work = overrun_every_5th};
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();

    REQUIRE(s_steady.done && s_overrun.done);
    /* The host may delay a wake-up by a tick or two (the POSIX port runs tasks
     * as pthreads), so allow 2 ticks of latency per cycle, never accumulated:
     * drift (vTaskDelay) grows by the work time every cycle and still fails. */
    for (uint32_t c = 1; c < 20; c++) {
        const TickType_t offset = s_steady.wake[c] - s_steady.wake[0];
        CHECK(offset >= c * 5u && offset <= c * 5u + 2u);
    }
    CHECK(s_steady.misses <= 1u);

    CHECK(s_overrun.misses >= 4u && s_overrun.misses <= 6u); /* cycles 4, 9, 14, 19 overran */
    /* after each overrun the task catches up and is back on the original grid */
    const TickType_t off12 = s_overrun.wake[12] - s_overrun.wake[0];
    CHECK(off12 >= 60u && off12 <= 62u);
}
