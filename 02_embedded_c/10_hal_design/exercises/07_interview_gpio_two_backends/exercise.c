#include "api.h"

/* TODO: write the four operations and a const gpio_ops_t table for them. */

static int exp_set(gpio_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask;
    return GPIO_OK;
}

static int exp_clear(gpio_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask;
    return GPIO_OK;
}

static int exp_toggle(gpio_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask;
    return GPIO_OK;
}

static int exp_read(gpio_port_t *p, uint32_t *levels) {
    (void)p;
    *levels = 0;
    return GPIO_OK;
}

static const gpio_ops_t kExpanderOps = {exp_set, exp_clear, exp_toggle, exp_read};

int expander_init(expander_t *e, const i2c_bus_t *bus, uint8_t addr) {
    /* TODO: read OUTPUT into the shadow */
    e->base = (gpio_port_t){&kExpanderOps, 0xFFu};
    e->bus = bus;
    e->addr = addr;
    e->out_shadow = 0;
    return GPIO_OK;
}
