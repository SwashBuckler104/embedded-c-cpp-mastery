/*
 * Solution 04 - Find the bug: the high-priority task that waits for everyone
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdbool.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

/* ===================== SOLUTION ===================== */

static StaticSemaphore_t s_buf;

SemaphoreHandle_t bus_lock_create(void) {
    /* A mutex has an owner, so the kernel can boost the owner's priority while
     * a higher-priority task waits (priority inheritance). It starts unlocked. */
    return xSemaphoreCreateMutexStatic(&s_buf);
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static SemaphoreHandle_t s_bus;
static volatile TickType_t s_motor_wait = 9999;

static void busy_until(TickType_t t) {
    while (xTaskGetTickCount() < t) {
    }
}

static void logger(void *arg) { /* priority 1 */
    (void)arg;
    xSemaphoreTake(s_bus, portMAX_DELAY);
    busy_until(20); /* a 20-tick bus transaction */
    xSemaphoreGive(s_bus);
    vTaskSuspend(NULL);
}

static void motor(void *arg) { /* priority 3 */
    (void)arg;
    vTaskDelay(2);
    const TickType_t asked = xTaskGetTickCount();
    xSemaphoreTake(s_bus, portMAX_DELAY);
    s_motor_wait = xTaskGetTickCount() - asked;
    xSemaphoreGive(s_bus);
    vTaskSuspend(NULL);
}

static void telemetry(void *arg) { /* priority 2, never touches the bus */
    (void)arg;
    vTaskDelay(3);
    busy_until(53);
    vTaskSuspend(NULL);
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(100);
    host_end_scheduler();
}

static void test_motor_waits_only_for_the_critical_section(void) {
    s_bus = bus_lock_create();
    if (!check(s_bus != NULL, __LINE__)) return;
    xTaskCreateStatic(logger, "log", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(motor, "motor", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(telemetry, "telem", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    printf("motor task waited %u ticks for the bus\n", (unsigned)s_motor_wait);
    /* With inheritance: the logger's remaining ~18 ticks. Without: ~51 (telemetry's hog too). */
    check(s_motor_wait <= 22u, __LINE__);
}

int main(void) {
    run("motor waits only for the critical section",
        test_motor_waits_only_for_the_critical_section);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
