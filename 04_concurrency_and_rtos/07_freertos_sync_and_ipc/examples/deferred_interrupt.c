/*
 * deferred_interrupt.c - a short ISR hands the work to a task with a task notification
 *
 * An interrupt handler (ISR) should be short: acknowledge the hardware, grab the data, and
 * wake a task that does the slow processing. Inside an ISR only the ...FromISR calls are
 * allowed (they never block), and if the ISR woke a task with a higher priority than the
 * one it interrupted, it asks for a context switch on the way out:
 *
 *     BaseType_t woken = pdFALSE;
 *     vTaskNotifyGiveFromISR(handler_task, &woken);   // count one event for the task
 *     portYIELD_FROM_ISR(woken);                      // switch to it as the ISR returns
 *
 *   ISR:   |ack+give|         |ack+give|ack+give|
 *   task:            [process]                   [process][process]   one per event
 *
 * A task notification used as a counter is a lighter, faster binary or counting semaphore
 * built into every task. The POSIX port has no real interrupts, so here the "ISR" is the
 * highest-priority task, running exactly the code a handler would. On a Cortex-M the same
 * function body goes into the vector table.
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include deferred_interrupt.c ../../freertos/build/libfreertos.a -pthread -o deferred_interrupt && ./deferred_interrupt
 */
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static TaskHandle_t s_handler;
static volatile uint32_t s_isr_count;
static volatile uint32_t s_events_processed;
static volatile uint32_t s_first_backlog; /* events waiting at the first take */

static void adc_isr_body(void) {
    BaseType_t woken = pdFALSE;
    s_isr_count++;                             /* "read the data register" */
    vTaskNotifyGiveFromISR(s_handler, &woken); /* +1 on the handler's notification count */
    portYIELD_FROM_ISR(woken);
}

static void handler_task(void *arg) {
    (void)arg;
    for (;;) {
        /* pdFALSE: take ONE event per call (count - 1), so a burst is processed one by one.
         * The return value is the count before the take: the backlog. */
        const uint32_t backlog = ulTaskNotifyTake(pdFALSE, 50);
        if (backlog == 0u) {
            host_end_scheduler(); /* no interrupt for 50 ticks: the run is over */
        }
        if (s_events_processed == 0u) {
            s_first_backlog = backlog;
        }
        s_events_processed++;
    }
}

/* Fires 20 "interrupts" in bursts of 5, one burst every 10 ticks. */
static void fake_interrupt_source(void *arg) {
    (void)arg;
    for (int i = 0; i < 20; i++) {
        adc_isr_body();
        if (i % 5 == 4) {
            vTaskDelay(10); /* the burst is over: let the handler catch up */
        }
    }
    vTaskSuspend(NULL);
}

int main(void) {
    s_handler = xTaskCreateStatic(handler_task, "adc", configMINIMAL_STACK_SIZE, NULL, 2,
                                  s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(fake_interrupt_source, "isr", configMINIMAL_STACK_SIZE, NULL,
                      configMAX_PRIORITIES - 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();

    printf("--- 1. Every interrupt is processed by the task ---\n");
    printf("interrupts = %u, events processed = %u  (the count lost none)\n", s_isr_count,
           s_events_processed);

    printf("\n--- 2. A burst queues up in the notification count ---\n");
    printf("backlog at the first take = %u  (the higher-priority \"ISR\" fired all 5 of the\n",
           s_first_backlog);
    printf("  first burst before the handler task ran even once)\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Every interrupt is processed by the task ---
 *   interrupts = 20, events processed = 20  (the count lost none)
 *
 *   --- 2. A burst queues up in the notification count ---
 *   backlog at the first take = 5  (the higher-priority "ISR" fired all 5 of the
 *     first burst before the handler task ran even once)
 */
