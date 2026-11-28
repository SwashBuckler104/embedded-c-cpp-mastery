/*
 * priorities_and_starvation.c - fixed-priority preemptive scheduling:
 *   - two busy tasks at the SAME priority share the CPU (time slicing, one
 *     tick each, configUSE_TIME_SLICING = 1)
 *   - a busy task at a LOWER priority never runs while a higher-priority
 *     task is ready: starvation. Higher-priority tasks must block.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_count_a, s_count_b, s_count_low;

static void busy_a(void *arg) {
    (void)arg;
    for (;;) {
        s_count_a++;
    }
}
static void busy_b(void *arg) {
    (void)arg;
    for (;;) {
        s_count_b++;
    }
}
static void low(void *arg) {
    (void)arg;
    for (;;) {
        s_count_low++;
    }
}

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(50));
    vTaskEndScheduler();
}

TEST(equal_priorities_share_lower_starves) {
    xTaskCreateStatic(busy_a, "a", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(busy_b, "b", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(low, "low", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    CHECK(s_count_a > 0u);
    CHECK(s_count_b > 0u);      /* time slicing gave both equal-priority tasks the CPU */
    CHECK_EQ(s_count_low, 0u);  /* never ran: always a ready higher-priority task */
}
