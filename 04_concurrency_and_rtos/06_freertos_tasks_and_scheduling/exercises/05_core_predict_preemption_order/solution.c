/*
 * Solution 05 - Predict the output: who runs when?
 *
 * BUILD AND RUN (after tools/fetch_freertos.sh has built the kernel)
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 *
 * Output:
 *   log: HMLlhxm
 *
 * H runs first and suspends; M runs, logs and blocks for 10 ticks; L runs,
 * logs L and l, and resumes H, which preempts it at once and logs h; back in
 * L, x; L suspends; the idle task runs until M wakes after 10 ticks and logs m.
 */
#include <stddef.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

static char s_log[32];
static size_t s_len;

/* Appends one letter to the log (in a critical section, so it is never torn). */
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

/* priority 1 */
static void task_L(void *p) {
    (void)p;
    log_char('L');
    /* 3rd: M is blocked in vTaskDelay; only L is left */
    vTaskPrioritySet(h_task_H, 3);
    log_char('l');
    /* 4th: H already has priority 3, so vTaskPrioritySet changed nothing */
    vTaskResume(h_task_H);
    log_char('x');
    /* 6th: H suspended again; L continues after vTaskResume */
    vTaskSuspend(NULL);
}

/* priority 2 */
static void task_M(void *p) {
    (void)p;
    log_char('M');
    /* 2nd: H suspended itself; M is now the highest Ready task */
    /* blocks for 10 ticks */
    vTaskDelay(10);
    log_char('m');
    /* 7th: ten ticks after M blocked (L has long since suspended) */
    vTaskSuspend(NULL);
}

/* priority 3 */
static void task_H(void *p) {
    (void)p;
    log_char('H');
    /* 1st: H has the highest priority of the three, so it runs first */
    /* waits until L resumes it */
    vTaskSuspend(NULL);
    log_char('h');
    /* 5th: vTaskResume made H Ready, and H outranks L: H runs inside that call */
    vTaskSuspend(NULL);
}

/* priority 4: sleeps 40 ticks, then stops the scheduler */
static void supervisor(void *p) {
    (void)p;
    vTaskDelay(40);
    host_end_scheduler();
}

int main(void) {
    h_task_H = xTaskCreateStatic(task_H, "H", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[0],
                                 &s_tcb[0]);
    xTaskCreateStatic(task_M, "M", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(task_L, "L", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[3],
                      &s_tcb[3]);
    vTaskStartScheduler();
    printf("log: %s\n", s_log);
    return 0;
}
