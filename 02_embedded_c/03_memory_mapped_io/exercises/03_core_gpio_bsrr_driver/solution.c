#include "api.h"

void gpio_set(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->BSRR, pins); }

void gpio_clear(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->BSRR, (uint32_t)pins << 16); }

void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value) {
    uint32_t set = (uint32_t)(mask & value);
    uint32_t reset = (uint32_t)(mask & (uint16_t)~value);
    mmio_write(&g->BSRR, reset << 16 | set);
}

void gpio_toggle(gpio_regs_t *g, uint16_t pins) {
    uint32_t odr = mmio_read(&g->ODR);
    uint32_t high = odr & pins;          /* currently high: reset them */
    uint32_t low = ~odr & pins & 0xFFFFu; /* currently low: set them */
    mmio_write(&g->BSRR, high << 16 | low);
}

bool gpio_read_input(const gpio_regs_t *g, unsigned pin) {
    return pin < 16u && ((mmio_read(&g->IDR) >> pin) & 1u) != 0u;
}
