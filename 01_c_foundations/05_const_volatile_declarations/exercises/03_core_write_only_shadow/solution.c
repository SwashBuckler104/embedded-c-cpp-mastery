#include "api.h"

static void flush(wo_port_t *p) { *p->reg = p->shadow; /* the only register access */ }

void wo_port_init(wo_port_t *p, volatile uint32_t *reg, uint32_t initial) {
    p->reg = reg;
    p->shadow = initial;
    flush(p);
}

void wo_port_set(wo_port_t *p, uint32_t mask) {
    p->shadow |= mask;
    flush(p);
}

void wo_port_clear(wo_port_t *p, uint32_t mask) {
    p->shadow &= ~mask;
    flush(p);
}

void wo_port_toggle(wo_port_t *p, uint32_t mask) {
    p->shadow ^= mask;
    flush(p);
}

void wo_port_write_field(wo_port_t *p, uint32_t mask, uint32_t value) {
    p->shadow = (p->shadow & ~mask) | (value & mask);
    flush(p);
}

uint32_t wo_port_get(const wo_port_t *p) { return p->shadow; }
