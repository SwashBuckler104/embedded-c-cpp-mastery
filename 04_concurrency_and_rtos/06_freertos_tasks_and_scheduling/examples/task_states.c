/*
 * task_states.c - every task is Running, Ready, Blocked (waiting for time or
 * an event, with an optional timeout), Suspended (until vTaskResume), or
 * Deleted. eTaskGetState() reports it; the scheduler only ever picks from Ready.
 */
#include "FreeRTOS.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[3];
static StackType_t s_stack[3][configMINIMAL_STACK_SIZE];
static TaskHandle_t s_sleeper, s_parked;
static eTaskState s_seen_sleeper, s_seen_parked, s_seen_self;

static void sleeper(void *arg) {
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000)); /* Blocked on time */
    }
}

static void parked(void *arg) {
    (void)arg;
    vTaskSuspend(NULL); /* Suspended until someone calls vTaskResume */
    for (;;) {
        vTaskDelay(1);
    }
}

static void observer(void *arg) {
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(5)); /* let the others reach their waiting states */
    s_seen_sleeper = eTaskGetState(s_sleeper);
    s_seen_parked = eTaskGetState(s_parked);
    s_seen_self = eTaskGetState(xTaskGetCurrentTaskHandle());
    vTaskEndScheduler();
}

TEST(states_are_reported) {
    s_sleeper = xTaskCreateStatic(sleeper, "sleep", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0],
                                  &s_tcb[0]);
    s_parked = xTaskCreateStatic(parked, "park", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1],
                                 &s_tcb[1]);
    xTaskCreateStatic(observer, "obs", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[2], &s_tcb[2]);
    vTaskStartScheduler();
    CHECK_EQ(s_seen_sleeper, eBlocked);
    CHECK_EQ(s_seen_parked, eSuspended);
    CHECK_EQ(s_seen_self, eRunning);
}
