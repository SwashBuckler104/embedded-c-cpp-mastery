/*
 * Exercise 06 - interview (20-30 min) - Wait for subsystems with an event group
 *
 * At boot, the flight-control task must not start until the IMU, the barometer and the GPS have
 * all initialised. It also must not wait forever: if any of them fails to come up within a
 * deadline, it reports which ones are missing and enters a degraded mode. An event group (a set
 * of bits that tasks set and wait on, with any/all semantics) does exactly this.
 *
 *     #define READY_IMU  (1u << 0)
 *     #define READY_BARO (1u << 1)
 *     #define READY_GPS  (1u << 2)
 *     #define READY_ALL  (READY_IMU | READY_BARO | READY_GPS)
 *
 *     void startup_init(void);                        // create the event group statically
 *     void subsystem_ready(EventBits_t bit);          // called by each driver task when it is up
 *     // Block until all three are ready or timeout expires. Returns the bits that WERE set.
 *     EventBits_t wait_for_subsystems(TickType_t timeout);
 *
 * RULES
 *   - xEventGroupCreateStatic, xEventGroupSetBits, and xEventGroupWaitBits(group, READY_ALL,
 *     pdFALSE, pdTRUE, timeout). Don't clear the bits on exit (other tasks may also wait), and
 *     wait for all bits.
 *   - The return value tells the caller exactly which subsystems are missing after a timeout.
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
#include "event_groups.h"
#include "task.h"

#define READY_IMU (1u << 0)
#define READY_BARO (1u << 1)
#define READY_GPS (1u << 2)
#define READY_ALL (READY_IMU | READY_BARO | READY_GPS)

/* ===================== YOUR CODE ===================== */

void startup_init(void) { /* TODO */ }

void subsystem_ready(EventBits_t bit) { (void)bit; /* TODO */ }

EventBits_t wait_for_subsystems(TickType_t timeout) {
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
    host_end_scheduler();
}

static void test_waits_for_all_reports_missing_on_timeout(void) {
    startup_init();
    xTaskCreateStatic(driver, "imu", configMINIMAL_STACK_SIZE, (void *)&kImu, 2, s_stack[0],
                      &s_tcb[0]);
    xTaskCreateStatic(driver, "baro", configMINIMAL_STACK_SIZE, (void *)&kBaro, 2, s_stack[1],
                      &s_tcb[1]);
    xTaskCreateStatic(driver, "gps", configMINIMAL_STACK_SIZE, (void *)&kGps, 2, s_stack[2],
                      &s_tcb[2]);
    xTaskCreateStatic(flight_control, "fc", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[3],
                      &s_tcb[3]);
    vTaskStartScheduler();
    /* GPS missing */
    check_eq((uintmax_t)s_first_result, (uintmax_t)(READY_IMU | READY_BARO), __LINE__);
    check(s_first_wait >= 25u, __LINE__);                       /* really waited the full timeout */
    check_eq((uintmax_t)s_second_result, (uintmax_t)READY_ALL, __LINE__);
}

int main(void) {
    run("waits for all reports missing on timeout", test_waits_for_all_reports_missing_on_timeout);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. xEventGroupWaitBits returns the bit values at the moment it returned (on success or on
 *    timeout).
 *
 * 2. xClearOnExit = pdFALSE, xWaitForAllBits = pdTRUE.
 *
 * 3. From an ISR use xEventGroupSetBitsFromISR, which defers the work to the timer daemon task.
 *    That requires configUSE_TIMERS and INCLUDE_xTimerPendFunctionCall, both enabled in this
 *    course's config.
 *
 * FOLLOW-UP QUESTIONS
 *   - Event group vs three semaphores vs task notifications with bits: when does each fit?
 *   - What's xEventGroupSync for? (A rendezvous: each task sets its bit and waits for everyone.)
 */
