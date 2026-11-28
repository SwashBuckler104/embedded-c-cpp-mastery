#include "api.h"

bool handle_rx_irq(irq_regs_t *r) {
    const uint32_t pending = r->ISR;
    if ((pending & IRQ_RX) != 0u) {
        r->ICR = pending; /* acknowledge */
        return true;
    }
    return false;
}
