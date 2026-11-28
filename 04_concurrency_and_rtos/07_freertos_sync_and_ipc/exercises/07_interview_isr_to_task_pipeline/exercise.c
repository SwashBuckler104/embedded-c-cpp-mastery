#include "api.h"
#include "queue.h"

void can_rx_init(void) { /* TODO */ }

void can_rx_isr(const can_frame_t *f) { (void)f; /* TODO */ }

bool can_rx_get(can_frame_t *out, TickType_t timeout) {
    (void)out;
    (void)timeout;
    return false; /* TODO */
}

uint32_t can_rx_overruns(void) { return 0; /* TODO */ }
