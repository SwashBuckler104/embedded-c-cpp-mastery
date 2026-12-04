/*
 * Solution 07 - An ISR-to-task pipeline that never blocks the ISR
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

typedef struct {
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
} can_frame_t;
#define RX_DEPTH 8

/* ===================== SOLUTION ===================== */

static StaticQueue_t s_q_buf;
static uint8_t s_q_storage[RX_DEPTH * sizeof(can_frame_t)];
static QueueHandle_t s_q;
static atomic_uint_least32_t s_overruns; /* written in the ISR, read by tasks */

void can_rx_init(void) {
    s_q = xQueueCreateStatic(RX_DEPTH, sizeof(can_frame_t), s_q_storage, &s_q_buf);
    atomic_store_explicit(&s_overruns, 0u, memory_order_relaxed);
}

void can_rx_isr(const can_frame_t *f) {
    BaseType_t woken = pdFALSE;
    if (xQueueSendToBackFromISR(s_q, f, &woken) != pdPASS) {
        /* full: never block in an ISR; drop and count */
        atomic_fetch_add_explicit(&s_overruns, 1u, memory_order_relaxed);
    }
    portYIELD_FROM_ISR(woken);
}

bool can_rx_get(can_frame_t *out, TickType_t timeout) {
    return xQueueReceive(s_q, out, timeout) == pdTRUE;
}

uint32_t can_rx_overruns(void) {
    return (uint32_t)atomic_load_explicit(&s_overruns, memory_order_relaxed);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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
    host_end_scheduler();
}

static void test_isr_never_blocks_drops_are_counted(void) {
    can_rx_init();
    xTaskCreateStatic(isr_source, "isr", configMINIMAL_STACK_SIZE, NULL, configMAX_PRIORITIES - 2,
                      s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(processor, "proc", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    check(s_received > 0u, __LINE__);
    /* every frame accounted for */
    check_eq((uintmax_t)(s_received + can_rx_overruns()), (uintmax_t)((uint32_t)FRAMES), __LINE__);
    /* bursts overflowed the queue */
    check(can_rx_overruns() > 0u, __LINE__);
    check_eq((uintmax_t)s_out_of_order, 0u, __LINE__);
    check_eq((uintmax_t)s_corrupt, 0u, __LINE__);
}

int main(void) {
    run("isr never blocks drops are counted", test_isr_never_blocks_drops_are_counted);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
