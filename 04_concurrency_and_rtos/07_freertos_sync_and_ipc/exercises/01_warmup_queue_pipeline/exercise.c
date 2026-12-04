/*
 * Exercise 01 - warm-up (15 min) - A two-stage queue pipeline
 *
 * Build a pipeline: sampler -> queue A -> filter -> queue B -> (checks). The filter task
 * receives raw samples, scales them (out = raw * 2 + 1), and forwards them. Both queues are
 * created statically, and the filter runs forever.
 *
 *     #define PIPE_DEPTH 4
 *     // Create both queues and the filter task (priority 2). false on failure.
 *     bool pipeline_create(void);
 *     QueueHandle_t pipeline_input(void);    // queue A: int32_t items
 *     QueueHandle_t pipeline_output(void);   // queue B: int32_t items
 *
 * RULES
 *   - xQueueCreateStatic with static storage and StaticQueue_t buffers.
 *   - The filter blocks indefinitely on receive (portMAX_DELAY) and on send.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#define PIPE_DEPTH 4

/* ===================== YOUR CODE ===================== */

bool pipeline_create(void) {
    return false; /* TODO */
}

QueueHandle_t pipeline_input(void) { return NULL; /* TODO */ }

QueueHandle_t pipeline_output(void) { return NULL; /* TODO */ }

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static StaticTask_t s_check_tcb[2];
static StackType_t s_check_stack[2][configMINIMAL_STACK_SIZE];
static volatile int s_ok_count, s_bad_count;

static void sampler(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 100; i++) {
        xQueueSend(pipeline_input(), &i, portMAX_DELAY);
    }
    vTaskSuspend(NULL);
}

static void sink(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 100; i++) {
        int32_t v;
        if (xQueueReceive(pipeline_output(), &v, pdMS_TO_TICKS(100)) != pdTRUE) {
            break;
        }
        if (v == i * 2 + 1) {
            s_ok_count++;
        } else {
            s_bad_count++;
        }
    }
    host_end_scheduler();
}

static void test_pipeline_transforms_in_order(void) {
    if (!check(pipeline_create(), __LINE__)) return;
    if (!check(pipeline_input() != NULL && pipeline_output() != NULL, __LINE__)) return;
    xTaskCreateStatic(sampler, "samp", configMINIMAL_STACK_SIZE, NULL, 3, s_check_stack[0],
                      &s_check_tcb[0]);
    xTaskCreateStatic(sink, "sink", configMINIMAL_STACK_SIZE, NULL, 1, s_check_stack[1],
                      &s_check_tcb[1]);
    vTaskStartScheduler();
    check_eq((uintmax_t)s_ok_count, 100, __LINE__);
    check_eq((uintmax_t)s_bad_count, 0, __LINE__);
}

int main(void) {
    run("pipeline transforms in order", test_pipeline_transforms_in_order);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Storage for a queue is uint8_t storage[PIPE_DEPTH * sizeof(int32_t)].
 *
 * 2. for (;;) { int32_t v; xQueueReceive(a, &v, portMAX_DELAY); v = v * 2 + 1; xQueueSend(b, &v,
 *    portMAX_DELAY); }
 *
 * 3. Queues copy items by value. To pass large buffers, queue a pointer (into a pool) instead, and
 *    think about ownership.
 */
