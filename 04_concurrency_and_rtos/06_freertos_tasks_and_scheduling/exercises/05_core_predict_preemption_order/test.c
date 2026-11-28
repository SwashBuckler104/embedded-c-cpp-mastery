#include <string.h>

#include "FreeRTOS.h"
#include "emb_test.h"
#include "task.h"

static char s_log[32];
static size_t s_len;
static void log_char(char c) {
    taskENTER_CRITICAL();
    if (s_len + 1u < sizeof s_log) {
        s_log[s_len++] = c;
        s_log[s_len] = '\0';
    }
    taskEXIT_CRITICAL();
}

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static TaskHandle_t h_task_H;

static void task_L(void *p) {
    (void)p;
    log_char('L');
    vTaskPrioritySet(h_task_H, 3);
    log_char('l');
    vTaskResume(h_task_H);
    log_char('x');
    vTaskSuspend(NULL);
}

static void task_M(void *p) {
    (void)p;
    log_char('M');
    vTaskDelay(10);
    log_char('m');
    vTaskSuspend(NULL);
}

static void task_H(void *p) {
    (void)p;
    log_char('H');
    vTaskSuspend(NULL);
    log_char('h');
    vTaskSuspend(NULL);
}

static void supervisor(void *p) {
    (void)p;
    vTaskDelay(40);
    vTaskEndScheduler();
}

TEST(predict_preemption_order) {
    h_task_H = xTaskCreateStatic(task_H, "H", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[0],
                                 &s_tcb[0]);
    xTaskCreateStatic(task_M, "M", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(task_L, "L", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    char expected[40];
    memcpy(expected, s_log, s_len + 1u);
    expected[s_len] = '\n';
    expected[s_len + 1u] = '\0';
    CHECK_ANSWER_TEXT(expected);
}
