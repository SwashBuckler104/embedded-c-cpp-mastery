#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_sup_tcb;
static StackType_t s_sup_stack[configMINIMAL_STACK_SIZE];

static void supervisor(void *arg) {
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(200));
    vTaskEndScheduler();
}

TEST(workers_run_to_completion_without_heap) {
    const size_t heap_before = xPortGetFreeHeapSize();
    CHECK_EQ(create_workers(), NUM_WORKERS);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 1,
                      s_sup_stack, &s_sup_tcb);
    CHECK_EQ(xPortGetFreeHeapSize(), heap_before); /* nothing came from the FreeRTOS heap */
    vTaskStartScheduler();
    CHECK_EQ(g_finished, NUM_WORKERS);
    CHECK_EQ(g_total, ITERATIONS * (1u + 2u + 3u));
}
