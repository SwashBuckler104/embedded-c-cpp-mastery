/*
 * Exercise 05 - core (20 min) - Count every event with task notifications
 *
 * An encoder ISR fires in bursts, and the handler task must process every edge. A binary
 * semaphore would lose edges in a burst (exercise 02). Use the task's own notification value as
 * a counting semaphore. It's faster and smaller than a separate semaphore object, and it's the
 * FreeRTOS-recommended way to unblock one specific task.
 *
 *     void encoder_init(TaskHandle_t handler);    // remember which task to notify
 *     void encoder_isr(void);                     // "ISR": count one edge
 *     // Handler side: block up to timeout for edges; return how many arrived (0 on timeout),
 *     // taking ALL pending edges at once.
 *     uint32_t encoder_take_edges(TickType_t timeout);
 *
 * RULES
 *   - ISR: vTaskNotifyGiveFromISR(handler, &woken); portYIELD_FROM_ISR(woken);.
 *   - Handler: ulTaskNotifyTake(pdTRUE, timeout). pdTRUE clears the count to zero on exit and
 *     returns the count it had, so one wake-up processes a whole burst.
 *   - Notifications target exactly one task. Name one case where a queue or semaphore is still
 *     the right tool.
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

/* ===================== YOUR CODE ===================== */

static TaskHandle_t s_handler;

void encoder_init(TaskHandle_t handler) { s_handler = handler; }

void encoder_isr(void) { /* TODO */ }

uint32_t encoder_take_edges(TickType_t timeout) {
    (void)timeout;
    return 0; /* TODO */
}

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

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_total, s_wakeups;
enum { BURSTS = 10, EDGES_PER_BURST = 7 };

static void handler(void *arg) {
    (void)arg;
    for (;;) {
        const uint32_t n = encoder_take_edges(pdMS_TO_TICKS(50));
        if (n == 0u) {
            host_end_scheduler(); /* quiet: all bursts processed */
        }
        s_total += n;
        s_wakeups++;
    }
}

static void isr_source(void *arg) {
    (void)arg;
    for (int b = 0; b < BURSTS; b++) {
        for (int e = 0; e < EDGES_PER_BURST; e++) {
            encoder_isr(); /* a burst: faster than the handler can run */
        }
        vTaskDelay(3);
    }
    vTaskSuspend(NULL);
}

static void test_no_edge_lost_and_bursts_batched(void) {
    const TaskHandle_t h = xTaskCreateStatic(handler, "enc", configMINIMAL_STACK_SIZE, NULL, 2,
                                             s_stack[0], &s_tcb[0]);
    encoder_init(h);
    xTaskCreateStatic(isr_source, "isr", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 2,
                      s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    check_eq((uintmax_t)s_total, (uintmax_t)((uint32_t)(BURSTS * EDGES_PER_BURST)), __LINE__);
    check(s_wakeups <= (uint32_t)BURSTS, __LINE__); /* one wake-up per burst, not one per edge */
}

int main(void) {
    run("no edge lost and bursts batched", test_no_edge_lost_and_bursts_batched);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. ulTaskNotifyTake(pdTRUE, ...) returns the value before clearing it. That's the number of
 *    edges since the last take.
 *
 * 2. With pdFALSE it decrements by one per call instead, which is like a counting semaphore taken
 *    one at a time.
 *
 * 3. Notifications can't have multiple waiting tasks, and the ISR can't know whether the task is
 *    listening. A queue is needed when there's data to carry or several consumers.
 */
