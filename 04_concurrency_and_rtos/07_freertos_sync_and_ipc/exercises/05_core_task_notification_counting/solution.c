/*
 * Solution 05 - Count every event with task notifications
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

/* ===================== SOLUTION ===================== */

static TaskHandle_t s_handler;

void encoder_init(TaskHandle_t handler) { s_handler = handler; }

void encoder_isr(void) {
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(s_handler, &woken); /* increments the task's notification value */
    portYIELD_FROM_ISR(woken);
}

uint32_t encoder_take_edges(TickType_t timeout) {
    /* pdTRUE: return the whole count and clear it, so one wake-up handles a burst */
    return (uint32_t)ulTaskNotifyTake(pdTRUE, timeout);
}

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
