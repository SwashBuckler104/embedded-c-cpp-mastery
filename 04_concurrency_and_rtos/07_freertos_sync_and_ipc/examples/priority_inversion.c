/*
 * priority_inversion.c - a high-priority task stuck behind a medium one, and the mutex fix
 *
 *   L (prio 1) takes the lock at tick 0, wakes H and M, and needs the lock until tick 20
 *   H (prio 3) runs at once and wants the lock: it blocks, waiting for L
 *   M (prio 2) then uses the CPU until tick 50; it never touches the lock
 *
 *   binary semaphore:  H blocks, M runs ticks 0..50, only then L finishes:  H waits 50
 *   mutex:             H blocks, L inherits H's priority, M cannot preempt it,
 *                      L finishes at tick 20:                               H waits 20
 *
 * With a semaphore, H's wait depends on how long M runs: "unbounded" priority inversion.
 * A FreeRTOS mutex has priority inheritance, so H waits only for L's critical section.
 * Ticks count from the moment L takes the lock. On a busy PC a wait can be off by a tick,
 * so this file has no expected output.
 *
 * The kernel can run only once per process, so the semaphore case runs in a child process
 * made with fork(), and the mutex case in the parent.
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include priority_inversion.c ../../freertos/build/libfreertos.a -pthread -o priority_inversion && ./priority_inversion
 */
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static StaticSemaphore_t s_lock_buf;
static SemaphoreHandle_t s_lock;
static TaskHandle_t s_high, s_medium;
static volatile TickType_t s_t0; /* the tick at which L took the lock */
static volatile TickType_t s_h_wait;

/* Simulated work: use the CPU until `t` ticks after s_t0. */
static void busy_until(TickType_t t) {
    while ((TickType_t)(xTaskGetTickCount() - s_t0) < t) {
    }
}

static void low(void *arg) {
    (void)arg;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_t0 = xTaskGetTickCount();
    vTaskSuspendAll(); /* wake both before either runs; then the highest, H, goes first */
    xTaskNotifyGive(s_medium);
    xTaskNotifyGive(s_high);
    xTaskResumeAll();
    busy_until(20); /* the rest of the critical section */
    xSemaphoreGive(s_lock);
    vTaskSuspend(NULL);
}

static void high(void *arg) {
    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY); /* wait for L's start signal */
    const TickType_t asked = xTaskGetTickCount();
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_h_wait = xTaskGetTickCount() - asked;
    xSemaphoreGive(s_lock);
    vTaskSuspend(NULL);
}

static void medium(void *arg) {
    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    busy_until(50); /* a CPU hog that never touches the lock */
    vTaskSuspend(NULL);
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(200);
    host_end_scheduler();
}

/* Runs the scenario once and returns how many ticks H waited for the lock. */
static TickType_t measure(bool use_mutex) {
    if (use_mutex) {
        s_lock = xSemaphoreCreateMutexStatic(&s_lock_buf);
    } else {
        s_lock = xSemaphoreCreateBinaryStatic(&s_lock_buf);
        xSemaphoreGive(s_lock); /* a binary semaphore starts empty; make it "unlocked" */
    }
    xTaskCreateStatic(low, "L", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[0], &s_tcb[0]);
    s_high = xTaskCreateStatic(high, "H", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[1],
                               &s_tcb[1]);
    s_medium = xTaskCreateStatic(medium, "M", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[2],
                                 &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[3],
                      &s_tcb[3]);
    vTaskStartScheduler();
    return s_h_wait;
}

int main(void) {
    printf("--- 1. Binary semaphore as the lock: unbounded inversion ---\n");
    fflush(stdout); /* so the child does not print a second copy of this line */
    const pid_t child = fork();
    if (child == 0) {
        const TickType_t wait = measure(false);
        printf("H waited %u ticks  (M ran to tick 50 before L could finish)\n",
               (unsigned)wait);
        return 0;
    }
    int status = 0;
    waitpid(child, &status, 0);

    printf("\n--- 2. Mutex as the lock: priority inheritance bounds the wait ---\n");
    const TickType_t wait = measure(true);
    printf("H waited %u ticks  (only L's critical section, up to tick 20)\n",
           (unsigned)wait);
    return 0;
}
