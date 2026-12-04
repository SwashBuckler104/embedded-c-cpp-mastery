/*
 * Solution 01 - A two-stage queue pipeline
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#define PIPE_DEPTH 4

/* ===================== SOLUTION ===================== */

static StaticQueue_t s_qa_buf, s_qb_buf;
static uint8_t s_qa_storage[PIPE_DEPTH * sizeof(int32_t)];
static uint8_t s_qb_storage[PIPE_DEPTH * sizeof(int32_t)];
static QueueHandle_t s_qa, s_qb;
static StaticTask_t s_tcb;
static StackType_t s_stack[configMINIMAL_STACK_SIZE];

static void filter_task(void *arg) {
    (void)arg;
    for (;;) {
        int32_t v;
        xQueueReceive(s_qa, &v, portMAX_DELAY);
        v = v * 2 + 1;
        xQueueSend(s_qb, &v, portMAX_DELAY);
    }
}

bool pipeline_create(void) {
    s_qa = xQueueCreateStatic(PIPE_DEPTH, sizeof(int32_t), s_qa_storage, &s_qa_buf);
    s_qb = xQueueCreateStatic(PIPE_DEPTH, sizeof(int32_t), s_qb_storage, &s_qb_buf);
    if (s_qa == NULL || s_qb == NULL) {
        return false;
    }
    return xTaskCreateStatic(filter_task, "filter", configMINIMAL_STACK_SIZE, NULL, 2, s_stack,
                             &s_tcb) != NULL;
}

QueueHandle_t pipeline_input(void) { return s_qa; }

QueueHandle_t pipeline_output(void) { return s_qb; }

/* ============ CHECKS (same as exercise.c) ============ */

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
