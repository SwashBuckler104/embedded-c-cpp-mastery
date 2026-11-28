#include <stdatomic.h>

#include "api.h"
#include "queue.h"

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
