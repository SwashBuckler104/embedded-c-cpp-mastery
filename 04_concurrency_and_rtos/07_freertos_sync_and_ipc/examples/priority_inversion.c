/*
 * priority_inversion.c - the classic unbounded priority inversion, measured.
 *
 *   L (prio 1) takes the lock and works for 20 ticks
 *   H (prio 3) wakes at tick 2 and needs the lock: it blocks
 *   M (prio 2) wakes at tick 3 and hogs the CPU for 50 ticks
 *
 * With a BINARY SEMAPHORE as the lock, M preempts L (L is only priority 1),
 * so H waits for M too: ~50 ticks, unbounded in general.
 * With a MUTEX, FreeRTOS applies PRIORITY INHERITANCE: while H waits, L runs
 * at H's priority, M can't preempt it, and H waits only for L's critical
 * section: ~18 ticks. (The same mechanism was famously the fix for the Mars
 * Pathfinder resets in 1997.)
 */
#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "emb_test.h"
#include "semphr.h"
#include "task.h"

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static StaticSemaphore_t s_lock_buf;
static SemaphoreHandle_t s_lock;
static TickType_t s_t0;
static volatile TickType_t s_h_wait;
static volatile bool s_done;

static void busy_until(TickType_t t) {
    while ((TickType_t)(xTaskGetTickCount() - s_t0) < t) {
    }
}

static void low(void *arg) {
    (void)arg;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    busy_until(20); /* critical section */
    xSemaphoreGive(s_lock);
    vTaskSuspend(NULL);
}

static void high(void *arg) {
    (void)arg;
    vTaskDelay(2);
    const TickType_t asked = xTaskGetTickCount();
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_h_wait = xTaskGetTickCount() - asked;
    xSemaphoreGive(s_lock);
    s_done = true;
    vTaskSuspend(NULL);
}

static void medium(void *arg) {
    (void)arg;
    vTaskDelay(3);
    busy_until(53); /* CPU hog that does not touch the lock */
    vTaskSuspend(NULL);
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(100);
    vTaskEndScheduler();
}

static TickType_t measure(bool use_mutex) {
    s_lock = use_mutex ? xSemaphoreCreateMutexStatic(&s_lock_buf)
                       : xSemaphoreCreateBinaryStatic(&s_lock_buf);
    if (!use_mutex) {
        xSemaphoreGive(s_lock); /* binary semaphores start empty */
    }
    s_done = false;
    s_t0 = 0;
    xTaskCreateStatic(low, "L", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(high, "H", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(medium, "M", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    return s_h_wait;
}

/* One scheduler session per process: this example measures the mutex case.
 * Change the argument to `false` to see the inversion (H waits ~51 ticks).
 * Exercise 04 makes you fix the semaphore version and measures both. */
TEST(mutex_bounds_the_inversion) {
    const TickType_t wait = measure(true);
    CHECK(s_done);
    CHECK(wait <= 20u); /* only L's remaining critical section, not M's 50 ticks */
}
