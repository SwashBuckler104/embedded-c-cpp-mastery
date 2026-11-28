#include <stdbool.h>

#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static volatile int s_handled;
static volatile bool s_timed_out_when_idle;
static volatile int s_after_burst;

static void handler(void *arg) {
    (void)arg;
    /* phase 1: no signal yet -> timeout */
    s_timed_out_when_idle = !wait_for_button(5);
    /* phase 2: one signal per press, handled promptly */
    for (int i = 0; i < 3; i++) {
        if (wait_for_button(50)) {
            s_handled++;
        }
    }
    /* phase 3: a burst of 3 presses while we were busy leaves ONE pending signal */
    vTaskDelay(20);
    while (wait_for_button(0)) {
        s_after_burst++;
    }
    vTaskEndScheduler();
}

static void isr_source(void *arg) {
    (void)arg;
    vTaskDelay(10);
    for (int i = 0; i < 3; i++) {
        button_isr();
        vTaskDelay(2);
    }
    vTaskDelay(3);
    button_isr(); /* burst while the handler sleeps */
    button_isr();
    button_isr();
    vTaskSuspend(NULL);
}

TEST(signals_wake_the_handler_and_saturate) {
    signal_init();
    xTaskCreateStatic(handler, "h", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(isr_source, "isr", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 2,
                      s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    CHECK(s_timed_out_when_idle);
    CHECK_EQ(s_handled, 3);
    CHECK_EQ(s_after_burst, 1); /* binary semaphore: three gives, one take */
}
