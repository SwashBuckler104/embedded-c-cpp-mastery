/*
 * priorities_and_starvation.c - equal priorities share the CPU, a lower one can starve
 *
 * Two tasks that never block, at the SAME priority, take turns: the kernel switches between
 * them on every tick (time slicing, configUSE_TIME_SLICING = 1). A task at a LOWER priority
 * never runs while a higher-priority task is ready: it starves. In a real design every
 * high-priority task must block regularly.
 *
 *   prio 2  a    XX..XX..XX..   take turns, one tick each
 *   prio 2  b    ..XX..XX..XX
 *   prio 1  low  ............   never gets the CPU
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include priorities_and_starvation.c ../../freertos/build/libfreertos.a -pthread -o priorities_and_starvation && ./priorities_and_starvation
 */
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_count_a, s_count_b, s_count_low;

static void busy_a(void *arg) {
    (void)arg;
    for (;;) {
        s_count_a++; /* never blocks */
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
    vTaskDelay(50);
    host_end_scheduler();
}

int main(void) {
    xTaskCreateStatic(busy_a, "a", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(busy_b, "b", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    xTaskCreateStatic(low, "low", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[2], &s_tcb[2]);
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[3],
                      &s_tcb[3]);
    vTaskStartScheduler(); /* 50 ticks of a and b, then the supervisor stops it */

    printf("--- 1. Equal priorities take turns ---\n");
    const uint32_t a = s_count_a;
    const uint32_t b = s_count_b;
    printf("a ran: %s, b ran: %s  (time slicing switched between them every tick)\n",
           a > 0u ? "yes" : "no", b > 0u ? "yes" : "no");

    printf("\n--- 2. A lower priority starves ---\n");
    printf("low counted to %u  (a higher-priority task was always ready)\n", s_count_low);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Equal priorities take turns ---
 *   a ran: yes, b ran: yes  (time slicing switched between them every tick)
 *
 *   --- 2. A lower priority starves ---
 *   low counted to 0  (a higher-priority task was always ready)
 */
