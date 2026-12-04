/*
 * queue_producer_consumer.c - a FreeRTOS queue carries messages between tasks, by value
 *
 * xQueueSend COPIES the item into storage the queue owns (here a static array), and
 * xQueueReceive copies it out. So the sender may reuse its variable at once. Send blocks
 * while the queue is full, receive blocks while it is empty, each with a timeout.
 *
 *   sensor task --xQueueSend--> [ m | m | m | m ] --xQueueReceive--> fusion task
 *   (prio 3)      copy in        4 slots, static      copy out         (prio 2)
 *
 * Queues are safe to use between tasks, and between an ISR and a task with the FromISR
 * versions of the calls.
 *
 * Needs the FreeRTOS library: run tools/fetch_freertos.sh once (see ../../freertos/README.md).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include queue_producer_consumer.c ../../freertos/build/libfreertos.a -pthread -o queue_producer_consumer && ./queue_producer_consumer
 */
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

typedef struct {
    uint32_t seq;
    int16_t accel_mg[3];
} imu_msg_t;

enum { DEPTH = 4, COUNT = 50 };
static StaticQueue_t s_qbuf;
static uint8_t s_qstorage[DEPTH * sizeof(imu_msg_t)];
static QueueHandle_t s_q;
static StaticTask_t s_tcb[2];
static StackType_t s_stack[2][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_received, s_bad, s_full_waits;

static void sensor_task(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= COUNT; i++) {
        const imu_msg_t m = {i, {(int16_t)i, 0, 1000}};
        if (uxQueueSpacesAvailable(s_q) == 0u) {
            s_full_waits++; /* the next send will block until fusion makes room */
        }
        xQueueSend(s_q, &m, portMAX_DELAY); /* copies m into the queue */
    }
    vTaskSuspend(NULL);
}

static void fusion_task(void *arg) {
    (void)arg;
    for (;;) {
        imu_msg_t m;
        if (xQueueReceive(s_q, &m, 20) == pdTRUE) { /* wait at most 20 ticks */
            s_received++;
            if (m.seq != s_received || m.accel_mg[0] != (int16_t)m.seq) {
                s_bad++;
            }
        } else {
            /* nothing for 20 ms: a real system would flag a sensor fault; here it is the end */
            host_end_scheduler();
        }
    }
}

int main(void) {
    s_q = xQueueCreateStatic(DEPTH, sizeof(imu_msg_t), s_qstorage, &s_qbuf);
    xTaskCreateStatic(sensor_task, "imu", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[0],
                      &s_tcb[0]);
    xTaskCreateStatic(fusion_task, "fuse", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1],
                      &s_tcb[1]);
    vTaskStartScheduler();

    printf("--- 1. Every message arrives, in order, intact ---\n");
    printf("received %u of %d, %u wrong  (each was copied in and out whole)\n", s_received,
           COUNT, s_bad);

    printf("\n--- 2. A full queue makes the faster sender wait ---\n");
    printf("the sender found the queue full %u times  (higher priority, so it fills the\n",
           s_full_waits);
    printf("  4 slots, blocks, and fusion drains one message each time)\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Every message arrives, in order, intact ---
 *   received 50 of 50, 0 wrong  (each was copied in and out whole)
 *
 *   --- 2. A full queue makes the faster sender wait ---
 *   the sender found the queue full 46 times  (higher priority, so it fills the
 *     4 slots, blocks, and fusion drains one message each time)
 */
