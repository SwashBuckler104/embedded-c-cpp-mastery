#include <stdbool.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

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
    vTaskEndScheduler();
}

TEST(motor_waits_only_for_the_critical_section) {
    s_bus = bus_lock_create();
    REQUIRE(s_bus != NULL);
    xTaskCreateStatic(logger, "log", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(motor, "motor", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(telemetry, "telem", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 4, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    printf("motor task waited %u ticks for the bus\n", (unsigned)s_motor_wait);
    /* With inheritance: the logger's remaining ~18 ticks. Without: ~51 (telemetry's hog too). */
    CHECK(s_motor_wait <= 22u);
}
