/*
 * Exercise 02 - warm-up (15 min) - Create tasks with static memory
 *
 * Create three worker tasks without any heap allocation: their stacks and control blocks are
 * static arrays, passed to xTaskCreateStatic. Each worker adds its id to a shared total
 * ITERATIONS times, then deletes itself.
 *
 *     #define NUM_WORKERS 3
 *     #define ITERATIONS  100
 *     // Create the workers (priorities 1, 2, 3 for ids 1, 2, 3). Return the number created.
 *     int create_workers(void);
 *     // Read by the checks after the scheduler stops.
 *     extern volatile uint32_t g_total;
 *     extern volatile uint32_t g_finished;
 *
 * Each worker loop: g_total += id; taskYIELD();, repeated ITERATIONS times, then g_finished++
 * inside a critical section, then vTaskDelete(NULL).
 *
 * RULES
 *   - configSUPPORT_STATIC_ALLOCATION is on. Use xTaskCreateStatic with static StaticTask_t and
 *     static StackType_t[configMINIMAL_STACK_SIZE] per task.
 *   - Pass each worker its id through pvParameters.
 *   - Protect the shared updates with taskENTER_CRITICAL()/taskEXIT_CRITICAL(). The workers have
 *     different priorities, so preemption can interleave them.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#define NUM_WORKERS 3
#define ITERATIONS 100
extern volatile uint32_t g_total;
extern volatile uint32_t g_finished;

/* ===================== YOUR CODE ===================== */

volatile uint32_t g_total;
volatile uint32_t g_finished;

int create_workers(void) {
    return 0; /* TODO: create NUM_WORKERS static tasks */
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. xTaskCreateStatic(worker, "w1", configMINIMAL_STACK_SIZE, (void *)(uintptr_t)1, 1,
 *    s_stack[0], &s_tcb[0]) returns the task handle, or NULL if a pointer argument was NULL.
 *
 * 2. In the worker, recover the id with (uint32_t)(uintptr_t)pvParameters.
 *
 * 3. A FreeRTOS task function must never return. End with vTaskDelete(NULL).
 */
