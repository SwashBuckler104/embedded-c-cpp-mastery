/*
 * queue_producer_consumer.c - FreeRTOS queues copy items BY VALUE into
 * storage owned by the queue (here: static storage). Send blocks while full,
 * receive blocks while empty, both with a timeout. The queue is the kernel's
 * thread-safe, ISR-safe (FromISR variants) message channel.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "emb_test.h"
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
static StaticTask_t s_tcb[3];
static StackType_t s_stack[3][configMINIMAL_STACK_SIZE];
static volatile uint32_t s_received, s_bad, s_timeouts;

static void sensor_task(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= COUNT; i++) {
        const imu_msg_t m = {i, {(int16_t)i, 0, 1000}};
        xQueueSend(s_q, &m, portMAX_DELAY); /* copies m; blocks while the queue is full */
    }
    vTaskSuspend(NULL);
}

static void fusion_task(void *arg) {
    (void)arg;
    for (;;) {
        imu_msg_t m;
        if (xQueueReceive(s_q, &m, pdMS_TO_TICKS(20)) == pdTRUE) {
            s_received++;
            s_bad += (m.seq != s_received) || (m.accel_mg[0] != (int16_t)m.seq);
        } else {
            s_timeouts++; /* no data for 20 ms: a real system would flag a sensor fault */
            if (s_received == COUNT) {
                vTaskEndScheduler();
            }
        }
    }
}

TEST(messages_arrive_in_order_by_value) {
    s_q = xQueueCreateStatic(DEPTH, sizeof(imu_msg_t), s_qstorage, &s_qbuf);
    REQUIRE(s_q != NULL);
    xTaskCreateStatic(sensor_task, "imu", configMINIMAL_STACK_SIZE, NULL, 3, s_stack[0], &s_tcb[0]);
    xTaskCreateStatic(fusion_task, "fuse", configMINIMAL_STACK_SIZE, NULL, 2, s_stack[1], &s_tcb[1]);
    vTaskStartScheduler();
    CHECK_EQ(s_received, COUNT);
    CHECK_EQ(s_bad, 0);
    CHECK(s_timeouts >= 1u); /* the final timeout is what ended the test */
}
