#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_total, s_wakeups;
enum { BURSTS = 10, EDGES_PER_BURST = 7 };

static void handler(void *arg) {
    (void)arg;
    for (;;) {
        const uint32_t n = encoder_take_edges(pdMS_TO_TICKS(50));
        if (n == 0u) {
            vTaskEndScheduler(); /* quiet: all bursts processed */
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

TEST(no_edge_lost_and_bursts_batched) {
    const TaskHandle_t h = xTaskCreateStatic(handler, "enc", configMINIMAL_STACK_SIZE, NULL, 2,
                                             s_stack[0], &s_tcb[0]);
    encoder_init(h);
    xTaskCreateStatic(isr_source, "isr", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 2,
                      s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    CHECK_EQ(s_total, (uint32_t)(BURSTS * EDGES_PER_BURST));
    CHECK(s_wakeups <= (uint32_t)BURSTS); /* one wake-up per burst, not one per edge */
}
