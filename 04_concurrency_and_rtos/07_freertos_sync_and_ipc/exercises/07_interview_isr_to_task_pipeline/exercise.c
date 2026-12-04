/*
 * Exercise 07 - interview (30-40 min) - An ISR-to-task pipeline that never blocks the ISR
 *
 * A CAN receive ISR must hand each frame to a processing task. The ISR may run in bursts faster
 * than the task, and it must never block. When the queue is full it drops the frame and counts
 * the overrun, so the system can report "lost N frames" instead of silently corrupting timing.
 *
 *     typedef struct { uint32_t id; uint8_t len; uint8_t data[8]; } can_frame_t;
 *     #define RX_DEPTH 8
 *
 *     void can_rx_init(void);                     // create the queue statically
 *     // "ISR": enqueue without blocking; on a full queue, count an overrun. Yields if it woke
 *     // a higher-priority task.
 *     void can_rx_isr(const can_frame_t *f);
 *     // Task side: wait up to timeout for the next frame.
 *     bool can_rx_get(can_frame_t *out, TickType_t timeout);
 *     uint32_t can_rx_overruns(void);
 *
 * RULES
 *   - xQueueSendToBackFromISR(q, f, &woken) returns errQUEUE_FULL instead of blocking. Count it.
 *     Then portYIELD_FROM_ISR(woken).
 *   - The overrun counter is written in the ISR and read in task context. On a 32-bit MCU a
 *     single aligned 32-bit read is atomic, but make the intent explicit (a C11 atomic, or a
 *     critical section for the read).
 *   - Frames that do get through arrive complete and in order (the checks test sequence numbers).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

void can_rx_init(void) { /* TODO */ }

void can_rx_isr(const can_frame_t *f) { (void)f; /* TODO */ }

bool can_rx_get(can_frame_t *out, TickType_t timeout) {
    (void)out;
    (void)timeout;
    return false; /* TODO */
}

uint32_t can_rx_overruns(void) { return 0; /* TODO */ }

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. The ISR never takes a timeout argument: FromISR APIs simply fail when they can't proceed.
 *
 * 2. if (xQueueSendToBackFromISR(s_q, f, &woken) != pdPASS) s_overruns++;
 *
 * 3. Should the ISR drop the newest frame or overwrite the oldest? For control messages the newest
 *    is usually more valuable. A depth-1 queue with xQueueOverwriteFromISR gives "latest only"
 *    semantics.
 *
 * FOLLOW-UP QUESTIONS
 *   - How deep should the queue be? (Worst-case burst length × processing time ÷ inter-frame
 *     time, plus margin. Then monitor the high-water mark with uxQueueMessagesWaiting.)
 *   - Where would you do the CAN ID filtering: hardware filters, the ISR, or the task?
 */
