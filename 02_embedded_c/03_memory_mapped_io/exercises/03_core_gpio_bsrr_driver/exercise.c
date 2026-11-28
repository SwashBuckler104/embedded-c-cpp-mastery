#include "api.h"

/* TODO: these "work" on plain RAM but read-modify-write ODR. Rewrite them
 * with single BSRR writes. */

void gpio_set(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->ODR, mmio_read(&g->ODR) | pins); }

void gpio_clear(gpio_regs_t *g, uint16_t pins) {
    mmio_write(&g->ODR, mmio_read(&g->ODR) & ~(uint32_t)pins);
}

void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value) {
    mmio_write(&g->ODR, (mmio_read(&g->ODR) & ~(uint32_t)mask) | (value & mask));
}

void gpio_toggle(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->ODR, mmio_read(&g->ODR) ^ pins); }

bool gpio_read_input(const gpio_regs_t *g, unsigned pin) {
    return (mmio_read(&g->IDR) >> pin) & 1u;
}
