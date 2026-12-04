/*
 * Solution 02 - Create tasks with static memory
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#define NUM_WORKERS 3
#define ITERATIONS 100
extern volatile uint32_t g_total;
extern volatile uint32_t g_finished;

/* ===================== SOLUTION ===================== */

volatile uint32_t g_total;
volatile uint32_t g_finished;

static StaticTask_t s_tcb[NUM_WORKERS];
static StackType_t s_stack[NUM_WORKERS][configMINIMAL_STACK_SIZE];

static void worker(void *pv) {
    const uint32_t id = (uint32_t)(uintptr_t)pv;
    for (int i = 0; i < ITERATIONS; i++) {
        taskENTER_CRITICAL(); /* preemption by a higher-priority worker can't split this */
        g_total += id;
        taskEXIT_CRITICAL();
        taskYIELD();
    }
    taskENTER_CRITICAL();
    g_finished++;
    taskEXIT_CRITICAL();
    vTaskDelete(NULL); /* a task function must never return */
}

int create_workers(void) {
    static const char *const kNames[NUM_WORKERS] = {"w1", "w2", "w3"};
    int created = 0;
    for (uint32_t i = 0; i < NUM_WORKERS; i++) {
        const TaskHandle_t h =
            xTaskCreateStatic(worker, kNames[i], configMINIMAL_STACK_SIZE,
                               (void *)(uintptr_t)(i + 1u),
                              (UBaseType_t)(i + 1u), s_stack[i], &s_tcb[i]);
        created += (h != NULL);
    }
    return created;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static StaticTask_t s_sup_tcb;
static StackType_t s_sup_stack[configMINIMAL_STACK_SIZE];

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(200));
    host_end_scheduler();
}

static void test_workers_run_to_completion_without_heap(void) {
    const size_t heap_before = xPortGetFreeHeapSize();
    check_eq((uintmax_t)create_workers(), (uintmax_t)NUM_WORKERS, __LINE__);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 1,
                      s_sup_stack, &s_sup_tcb);
    /* nothing came from the FreeRTOS heap */
    check_eq((uintmax_t)xPortGetFreeHeapSize(), (uintmax_t)heap_before, __LINE__);
    vTaskStartScheduler();
    check_eq((uintmax_t)g_finished, (uintmax_t)NUM_WORKERS, __LINE__);
    check_eq((uintmax_t)g_total, (uintmax_t)(ITERATIONS * (1u + 2u + 3u)), __LINE__);
}

int main(void) {
    run("workers run to completion without heap", test_workers_run_to_completion_without_heap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
