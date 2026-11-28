#include <stdint.h>

#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[5];
static StackType_t s_stack[5][configMINIMAL_STACK_SIZE];
static volatile EventBits_t s_first_result, s_second_result;
static volatile TickType_t s_first_wait;

typedef struct {
    EventBits_t bit;
    TickType_t delay;
} driver_cfg_t;

static void driver(void *arg) {
    const driver_cfg_t *cfg = arg;
    vTaskDelay(cfg->delay); /* initialisation time */
    subsystem_ready(cfg->bit);
    vTaskSuspend(NULL);
}

static const driver_cfg_t kImu = {READY_IMU, 5};
static const driver_cfg_t kBaro = {READY_BARO, 12};
static const driver_cfg_t kGps = {READY_GPS, 40}; /* slow GPS cold start */

static void flight_control(void *arg) {
    (void)arg;
    const TickType_t t0 = xTaskGetTickCount();
    s_first_result = wait_for_subsystems(25); /* GPS not up yet: times out */
    s_first_wait = xTaskGetTickCount() - t0;
    s_second_result = wait_for_subsystems(100); /* now everything arrives */
    vTaskEndScheduler();
}

TEST(waits_for_all_reports_missing_on_timeout) {
    startup_init();
    xTaskCreateStatic(driver, "imu", configMINIMAL_STACK_SIZE, (void *)&kImu, 2, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(driver, "baro", configMINIMAL_STACK_SIZE, (void *)&kBaro, 2, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(driver, "gps", configMINIMAL_STACK_SIZE, (void *)&kGps, 2, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(flight_control, "fc", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    CHECK_EQ(s_first_result, READY_IMU | READY_BARO); /* GPS missing */
    CHECK(s_first_wait >= 25u);                       /* really waited the full timeout */
    CHECK_EQ(s_second_result, READY_ALL);
}
