/*
 * Exercise 05 - core (15 min) - Predict the output: who runs when?
 *
 * TASK
 *   Three tasks log a letter each time they reach a point in their code.
 *   Do NOT run this program yet. Read the tasks and predict the complete
 *   log, in order, then write it on the GUESS line below. Then build, run,
 *   and compare.
 *
 *   The priorities are H = 3, M = 2, L = 1, and the scheduler starts with
 *   all three Ready. vTaskPrioritySet to the priority a task already has
 *   changes nothing.
 *
 * GUESS (one letter per log_char call, e.g. ABCabc):
 *
 * BUILD AND RUN (after tools/fetch_freertos.sh has built the kernel)
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
 *
 *   solution.c has the answer with a reason for each letter.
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
    vTaskPrioritySet(h_task_H, 3);
    log_char('l');
    vTaskResume(h_task_H);
    log_char('x');
    vTaskSuspend(NULL);
}

/* priority 2 */
static void task_M(void *p) {
    (void)p;
    log_char('M');
    /* blocks for 10 ticks */
    vTaskDelay(10);
    log_char('m');
    vTaskSuspend(NULL);
}

/* priority 3 */
static void task_H(void *p) {
    (void)p;
    log_char('H');
    /* waits until L resumes it */
    vTaskSuspend(NULL);
    log_char('h');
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

/*
 * HINTS (read one at a time)
 *
 * 1. At start, the highest-priority Ready task runs first, and runs until it
 *    blocks or suspends.
 *
 * 2. When a running task makes a higher-priority task Ready (by resuming it),
 *    the higher task runs immediately: preemption happens inside the
 *    vTaskResume call.
 *
 * 3. M wakes up from its delay ten ticks later. Where is L at that point?
 */
