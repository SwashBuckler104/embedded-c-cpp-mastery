/*
 * deferred_interrupt.c - keep ISRs short: acknowledge the hardware, grab the
 * data, and defer the processing to a task. The ISR uses the FromISR API
 * variants (never block, never use the normal versions) and requests a
 * context switch on exit if it woke a higher-priority task:
 *
 *     BaseType_t woken = pdFALSE;
 *     vTaskNotifyGiveFromISR(handler_task, &woken);
 *     portYIELD_FROM_ISR(woken);   // switch to the handler when the ISR returns
 *
 * Host model: the POSIX port has no real interrupts, so the "ISR" here is the
 * highest-priority task, calling exactly the code an interrupt handler would.
 * On a Cortex-M the same function body goes in the vector table.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static TaskHandle_t s_handler;
static volatile uint32_t s_events_processed;
static volatile uint32_t s_isr_count;

static void adc_isr_body(void) {
    BaseType_t woken = pdFALSE;
    s_isr_count++;                           /* "read the data register" */
    vTaskNotifyGiveFromISR(s_handler, &woken); /* counting notification: lighter than a semaphore */
    portYIELD_FROM_ISR(woken);
}

static void handler_task(void *arg) {
    (void)arg;
    for (;;) {
        /* pdFALSE: decrement by one per take, so bursts are processed one by one */
        if (ulTaskNotifyTake(pdFALSE, pdMS_TO_TICKS(50)) > 0u) {
            s_events_processed++;
        } else {
            vTaskEndScheduler(); /* quiet for 50 ms: done */
        }
    }
}

static void fake_interrupt_source(void *arg) {
    (void)arg;
    for (int i = 0; i < 20; i++) {
        adc_isr_body();
        if (i % 5 == 4) {
            vTaskDelay(1); /* bursts of 5 interrupts */
        }
    }
    vTaskSuspend(NULL);
}

TEST(every_interrupt_is_processed_by_the_task) {
    s_handler = xTaskCreateStatic(handler_task, "adc", configMINIMAL_STACK_SIZE, NULL, 2,
                                  s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(fake_interrupt_source, "isr", configMINIMAL_STACK_SIZE, NULL,
                      configMAX_PRIORITIES - 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    CHECK_EQ(s_isr_count, 20u);
    CHECK_EQ(s_events_processed, 20u); /* none lost, even in bursts */
}
