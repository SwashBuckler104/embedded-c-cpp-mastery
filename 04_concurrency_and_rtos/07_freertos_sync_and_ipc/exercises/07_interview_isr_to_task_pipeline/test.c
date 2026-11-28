#include <stdbool.h>

#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_received, s_out_of_order, s_corrupt;
enum { FRAMES = 60 };

static void isr_source(void *arg) {
    (void)arg;
    for (uint32_t seq = 1; seq <= FRAMES; seq++) {
        can_frame_t f = {0x120u + (seq % 4u), 8, {0}};
        for (int i = 0; i < 8; i++) {
            f.data[i] = (uint8_t)(seq + (uint32_t)i);
        }
        can_rx_isr(&f);
        if (seq % 20u == 0u) {
            vTaskDelay(5); /* bursts of 20 frames: more than RX_DEPTH, so some must drop */
        }
    }
    vTaskSuspend(NULL);
}

static void processor(void *arg) {
    (void)arg;
    uint32_t last = 0;
    can_frame_t f;
    while (can_rx_get(&f, pdMS_TO_TICKS(50))) {
        const uint32_t seq = f.data[0];
        bool ok = (f.len == 8);
        for (int i = 0; i < 8; i++) {
            ok = ok && f.data[i] == (uint8_t)(seq + (uint32_t)i);
        }
        s_corrupt += !ok;
        s_out_of_order += (seq <= last);
        last = seq;
        s_received++;
    }
    vTaskEndScheduler();
}

TEST(isr_never_blocks_drops_are_counted) {
    can_rx_init();
    xTaskCreateStatic(isr_source, "isr", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 2,
                      s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(processor, "proc", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    CHECK(s_received > 0u);
    CHECK_EQ(s_received + can_rx_overruns(), (uint32_t)FRAMES); /* every frame accounted for */
    CHECK(can_rx_overruns() > 0u);                              /* bursts overflowed the queue */
    CHECK_EQ(s_out_of_order, 0u);
    CHECK_EQ(s_corrupt, 0u);
}
