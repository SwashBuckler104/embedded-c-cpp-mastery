#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

/* ---- backend 1: on-chip GPIO with a set/reset register (simulated) ---- */
typedef struct {
    gpio_port_t base;
    uint32_t odr; /* output data register */
    uint32_t idr; /* input data register */
} mcu_port_t;

static int mcu_set(gpio_port_t *p, uint32_t mask) {
    if ((mask & ~p->valid_mask) != 0u) {
        return GPIO_EINVAL;
    }
    ((mcu_port_t *)p)->odr |= mask; /* on target: BSRR = mask */
    return GPIO_OK;
}
static int mcu_clear(gpio_port_t *p, uint32_t mask) {
    if ((mask & ~p->valid_mask) != 0u) {
        return GPIO_EINVAL;
    }
    ((mcu_port_t *)p)->odr &= ~mask; /* on target: BSRR = mask << 16 */
    return GPIO_OK;
}
static int mcu_toggle(gpio_port_t *p, uint32_t mask) {
    if ((mask & ~p->valid_mask) != 0u) {
        return GPIO_EINVAL;
    }
    ((mcu_port_t *)p)->odr ^= mask;
    return GPIO_OK;
}
static int mcu_read(gpio_port_t *p, uint32_t *levels) {
    *levels = ((mcu_port_t *)p)->idr;
    return GPIO_OK;
}
static const gpio_ops_t kMcuOps = {mcu_set, mcu_clear, mcu_toggle, mcu_read};

/* ---- the application: knows only gpio_port_t ---- */
static int status_led_pattern(gpio_port_t *p, uint32_t led, uint32_t enable) {
    int rc = p->ops->set(p, enable);
    rc = rc ? rc : p->ops->toggle(p, led);
    rc = rc ? rc : p->ops->toggle(p, led);
    rc = rc ? rc : p->ops->toggle(p, led);
    return rc;
}

/* ---- a simulated expander on a fake bus ---- */
typedef struct {
    uint8_t output, input;
    bool fail;
    unsigned writes, reads;
} fake_expander_t;

static int fake_bus(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx, size_t nrx) {
    fake_expander_t *x = self;
    if (x->fail || addr != 0x20 || ntx < 1u) {
        return -1;
    }
    if (ntx == 2u && nrx == 0u && tx[0] == EXP_REG_OUTPUT) {
        x->writes++;
        x->output = tx[1];
        return 0;
    }
    if (ntx == 1u && nrx == 1u && tx[0] <= EXP_REG_OUTPUT) {
        x->reads++;
        rx[0] = (tx[0] == EXP_REG_INPUT) ? x->input : x->output;
        return 0;
    }
    return -1;
}

static fake_expander_t g_x;
static const i2c_bus_t kBus = {fake_bus, &g_x};

TEST(same_application_code_on_both_backends) {
    mcu_port_t mcu = {{&kMcuOps, 0xFFFFu}, 0, 0};
    CHECK_EQ(status_led_pattern(&mcu.base, 1u << 5, 1u << 9), GPIO_OK);
    CHECK_EQ(mcu.odr, (1u << 9) | (1u << 5));

    g_x = (fake_expander_t){.output = 0x00};
    expander_t e;
    REQUIRE_EQ(expander_init(&e, &kBus, 0x20), GPIO_OK);
    CHECK_EQ(status_led_pattern(&e.base, 1u << 5, 1u << 1), GPIO_OK);
    CHECK_EQ(g_x.output, (1u << 1) | (1u << 5));
}

TEST(init_reads_the_latch_once) {
    g_x = (fake_expander_t){.output = 0x81};
    expander_t e;
    REQUIRE_EQ(expander_init(&e, &kBus, 0x20), GPIO_OK);
    CHECK_EQ(e.out_shadow, 0x81);
    CHECK_EQ(g_x.reads, 1u);
    CHECK_EQ(g_x.writes, 0u);
    CHECK_EQ(e.base.valid_mask, 0xFFu);
    CHECK_EQ(expander_init(&e, &kBus, 0x21), GPIO_EIO);
}

TEST(one_write_per_change_and_no_reads) {
    g_x = (fake_expander_t){.output = 0x00, .input = 0x5A};
    expander_t e;
    REQUIRE_EQ(expander_init(&e, &kBus, 0x20), GPIO_OK);
    gpio_port_t *p = &e.base;
    g_x.reads = 0;
    CHECK_EQ(p->ops->set(p, 0x03), GPIO_OK);
    CHECK_EQ(p->ops->clear(p, 0x01), GPIO_OK);
    CHECK_EQ(p->ops->toggle(p, 0x82), GPIO_OK);
    CHECK_EQ(g_x.output, 0x80);
    CHECK_EQ(g_x.writes, 3u);
    CHECK_EQ(g_x.reads, 0u); /* outputs come from the shadow, never from the chip */
    CHECK_EQ(p->ops->set(p, 0x80), GPIO_OK); /* already set */
    CHECK_EQ(p->ops->clear(p, 0x01), GPIO_OK); /* already clear */
    CHECK_EQ(g_x.writes, 3u);
    uint32_t levels = 0;
    CHECK_EQ(p->ops->read(p, &levels), GPIO_OK);
    CHECK_EQ(levels, 0x5Au); /* INPUT, not OUTPUT */
}

TEST(errors) {
    g_x = (fake_expander_t){.output = 0x00};
    expander_t e;
    REQUIRE_EQ(expander_init(&e, &kBus, 0x20), GPIO_OK);
    gpio_port_t *p = &e.base;
    CHECK_EQ(p->ops->set(p, 0x100), GPIO_EINVAL);
    CHECK_EQ(g_x.writes, 0u);
    g_x.fail = true;
    CHECK_EQ(p->ops->set(p, 0x01), GPIO_EIO);
    CHECK_EQ(e.out_shadow, 0x00); /* still matches the chip */
    uint32_t levels = 99;
    CHECK_EQ(p->ops->read(p, &levels), GPIO_EIO);
    CHECK_EQ(levels, 99u);
    g_x.fail = false;
    CHECK_EQ(p->ops->set(p, 0x01), GPIO_OK);
    CHECK_EQ(g_x.output, 0x01);
}
