#ifndef IRQ_ACK_API_H
#define IRQ_ACK_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    volatile const uint32_t ISR;
    volatile uint32_t ICR;
} irq_regs_t;
#define IRQ_RX (1u << 0)
#define IRQ_TX (1u << 1)
#define IRQ_ERR (1u << 3)
bool handle_rx_irq(irq_regs_t *r);
#endif
