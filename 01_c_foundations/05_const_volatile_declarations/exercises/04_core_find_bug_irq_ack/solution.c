#include "api.h"

bool handle_rx_irq(irq_regs_t *r) {
    if ((r->ISR & IRQ_RX) != 0u) {
        r->ICR = IRQ_RX; /* clear only what this handler serviced */
        return true;
    }
    return false;
}
