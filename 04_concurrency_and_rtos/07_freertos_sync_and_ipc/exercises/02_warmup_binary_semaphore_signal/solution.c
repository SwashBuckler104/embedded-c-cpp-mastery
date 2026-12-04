/*
 * Solution 02 - Signal a task from an "ISR" with a binary semaphore
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

/* ===================== SOLUTION ===================== */

static StaticSemaphore_t s_sem_buf;
static SemaphoreHandle_t s_sem;

void signal_init(void) { s_sem = xSemaphoreCreateBinaryStatic(&s_sem_buf); /* starts empty */ }

void button_isr(void) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_sem, &woken); /* never blocks; saturates at 1 */
    portYIELD_FROM_ISR(woken);            /* switch to the handler on exit if it outranks us */
}

bool wait_for_button(TickType_t timeout) { return xSemaphoreTake(s_sem, timeout) == pdTRUE; }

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
static volatile int s_handled;
static volatile bool s_timed_out_when_idle;
static volatile int s_after_burst;

static void handler(void *arg) {
    (void)arg;
    /* phase 1: no signal yet -> timeout */
    s_timed_out_when_idle = !wait_for_button(5);
    /* phase 2: one signal per press, handled promptly */
    for (int i = 0; i < 3; i++) {
        if (wait_for_button(50)) {
            s_handled++;
        }
    }
    /* phase 3: a burst of 3 presses while we were busy leaves ONE pending signal */
    vTaskDelay(20);
    while (wait_for_button(0)) {
        s_after_burst++;
    }
    host_end_scheduler();
}

static void isr_source(void *arg) {
    (void)arg;
    vTaskDelay(10);
    for (int i = 0; i < 3; i++) {
        button_isr();
        vTaskDelay(2);
    }
    vTaskDelay(3);
    button_isr(); /* burst while the handler sleeps */
    button_isr();
    button_isr();
    vTaskSuspend(NULL);
}

static void test_signals_wake_the_handler_and_saturate(void) {
    signal_init();
    xTaskCreateStatic(handler, "h", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(isr_source, "isr", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 2,
                      s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    check(s_timed_out_when_idle, __LINE__);
    check_eq((uintmax_t)s_handled, 3, __LINE__);
    check_eq((uintmax_t)s_after_burst, 1, __LINE__); /* binary semaphore: three gives, one take */
}

int main(void) {
    run("signals wake the handler and saturate", test_signals_wake_the_handler_and_saturate);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
