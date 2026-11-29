#include "api.h"

static expander_t *to_expander(gpio_port_t *p) {
    return (expander_t *)p; /* valid: base is the first member of expander_t */
}

static int read_reg(const expander_t *e, uint8_t reg, uint8_t *value) {
    return e->bus->write_read(e->bus->self, e->addr, &reg, 1, value, 1) == 0 ? GPIO_OK : GPIO_EIO;
}

static int write_latch(expander_t *e, uint8_t value) {
    if (value == e->out_shadow) {
        return GPIO_OK; /* nothing to change: no bus traffic */
    }
    const uint8_t tx[2] = {EXP_REG_OUTPUT, value};
    if (e->bus->write_read(e->bus->self, e->addr, tx, sizeof tx, NULL, 0) != 0) {
        return GPIO_EIO; /* the shadow still matches the chip */
    }
    e->out_shadow = value;
    return GPIO_OK;
}

static int exp_set(gpio_port_t *p, uint32_t mask) {
    expander_t *e = to_expander(p);
    if ((mask & ~p->valid_mask) != 0u) {
        return GPIO_EINVAL;
    }
    return write_latch(e, (uint8_t)(e->out_shadow | mask));
}

static int exp_clear(gpio_port_t *p, uint32_t mask) {
    expander_t *e = to_expander(p);
    if ((mask & ~p->valid_mask) != 0u) {
        return GPIO_EINVAL;
    }
    return write_latch(e, (uint8_t)(e->out_shadow & ~mask));
}

static int exp_toggle(gpio_port_t *p, uint32_t mask) {
    expander_t *e = to_expander(p);
    if ((mask & ~p->valid_mask) != 0u) {
        return GPIO_EINVAL;
    }
    return write_latch(e, (uint8_t)(e->out_shadow ^ mask));
}

static int exp_read(gpio_port_t *p, uint32_t *levels) {
    uint8_t v = 0;
    const int rc = read_reg(to_expander(p), EXP_REG_INPUT, &v);
    if (rc == GPIO_OK) {
        *levels = v;
    }
    return rc;
}

static const gpio_ops_t kExpanderOps = {exp_set, exp_clear, exp_toggle, exp_read};

int expander_init(expander_t *e, const i2c_bus_t *bus, uint8_t addr) {
    e->bus = bus;
    e->addr = addr;
    uint8_t latch = 0;
    const int rc = read_reg(e, EXP_REG_OUTPUT, &latch);
    if (rc != GPIO_OK) {
        return rc;
    }
    e->out_shadow = latch;
    e->base = (gpio_port_t){&kExpanderOps, 0xFFu};
    return GPIO_OK;
}
