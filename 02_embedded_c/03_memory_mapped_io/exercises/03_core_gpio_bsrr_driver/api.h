#ifndef GPIO_BSRR_API_H
#define GPIO_BSRR_API_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR;
    volatile const uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
} gpio_regs_t;

/* Register access layer: one-instruction inlines on target, simulated in the test. */
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);

void gpio_set(gpio_regs_t *g, uint16_t pins);
void gpio_clear(gpio_regs_t *g, uint16_t pins);
void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value);
void gpio_toggle(gpio_regs_t *g, uint16_t pins);
bool gpio_read_input(const gpio_regs_t *g, unsigned pin);
#endif
