#include "api.h"

void wo_port_init(wo_port_t *p, volatile uint32_t *reg, uint32_t initial) {
    p->reg = reg;
    p->shadow = initial;
    /* TODO: write the initial value to the register */
}

void wo_port_set(wo_port_t *p, uint32_t mask) {
    *p->reg |= mask; /* TODO: wrong - this reads a write-only register */
}

void wo_port_clear(wo_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask; /* TODO */
}

void wo_port_toggle(wo_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask; /* TODO */
}

void wo_port_write_field(wo_port_t *p, uint32_t mask, uint32_t value) {
    (void)p;
    (void)mask;
    (void)value; /* TODO */
}

uint32_t wo_port_get(const wo_port_t *p) {
    (void)p;
    return 0; /* TODO */
}
