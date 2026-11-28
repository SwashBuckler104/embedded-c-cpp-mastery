#include <stdint.h>

#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static volatile int s_ok_count, s_bad_count;

static void sampler(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 100; i++) {
        xQueueSend(pipeline_input(), &i, portMAX_DELAY);
    }
    vTaskSuspend(NULL);
}

static void sink(void *arg) {
    (void)arg;
    for (int32_t i = 0; i < 100; i++) {
        int32_t v;
        if (xQueueReceive(pipeline_output(), &v, pdMS_TO_TICKS(100)) != pdTRUE) {
            break;
        }
        if (v == i * 2 + 1) {
            s_ok_count++;
        } else {
            s_bad_count++;
        }
    }
    vTaskEndScheduler();
}

TEST(pipeline_transforms_in_order) {
    REQUIRE(pipeline_create());
    REQUIRE(pipeline_input() != NULL && pipeline_output() != NULL);
    xTaskCreateStatic(sampler, "samp", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(sink, "sink", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    CHECK_EQ(s_ok_count, 100);
    CHECK_EQ(s_bad_count, 0);
}
