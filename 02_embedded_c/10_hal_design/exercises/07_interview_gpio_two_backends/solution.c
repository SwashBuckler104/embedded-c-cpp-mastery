/*
 * Solution 07 - One GPIO interface, two backends
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define GPIO_OK 0
#define GPIO_EIO (-5)
#define GPIO_EINVAL (-22)

#define EXP_REG_INPUT 0x00u
#define EXP_REG_OUTPUT 0x01u

typedef struct {
    int (*write_read)(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx,
                      size_t nrx);
    void *self;
} i2c_bus_t;

typedef struct gpio_port gpio_port_t;

typedef struct {
    int (*set)(gpio_port_t *p, uint32_t mask);
    int (*clear)(gpio_port_t *p, uint32_t mask);
    int (*toggle)(gpio_port_t *p, uint32_t mask);
    int (*read)(gpio_port_t *p, uint32_t *levels);
} gpio_ops_t;

struct gpio_port {
    const gpio_ops_t *ops;
    uint32_t valid_mask;
};

typedef struct {
    gpio_port_t base;
    const i2c_bus_t *bus;
    uint8_t addr;
    uint8_t out_shadow;
} expander_t;

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static int fake_bus(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx,
                    size_t nrx) {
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

static void test_same_application_code_on_both_backends(void) {
    mcu_port_t mcu = {{&kMcuOps, 0xFFFFu}, 0, 0};
    check_eq((uintmax_t)status_led_pattern(&mcu.base, 1u << 5, 1u << 9), (uintmax_t)GPIO_OK,
             __LINE__);
    check_eq((uintmax_t)mcu.odr, (uintmax_t)((1u << 9) | (1u << 5)), __LINE__);

    g_x = (fake_expander_t){.output = 0x00};
    expander_t e;
    if (!check_eq((uintmax_t)expander_init(&e, &kBus, 0x20), (uintmax_t)GPIO_OK, __LINE__)) return;
    check_eq((uintmax_t)status_led_pattern(&e.base, 1u << 5, 1u << 1), (uintmax_t)GPIO_OK,
             __LINE__);
    check_eq((uintmax_t)g_x.output, (uintmax_t)((1u << 1) | (1u << 5)), __LINE__);
}

static void test_init_reads_the_latch_once(void) {
    g_x = (fake_expander_t){.output = 0x81};
    expander_t e;
    if (!check_eq((uintmax_t)expander_init(&e, &kBus, 0x20), (uintmax_t)GPIO_OK, __LINE__)) return;
    check_eq((uintmax_t)e.out_shadow, 0x81, __LINE__);
    check_eq((uintmax_t)g_x.reads, 1u, __LINE__);
    check_eq((uintmax_t)g_x.writes, 0u, __LINE__);
    check_eq((uintmax_t)e.base.valid_mask, 0xFFu, __LINE__);
    check_eq((uintmax_t)expander_init(&e, &kBus, 0x21), (uintmax_t)GPIO_EIO, __LINE__);
}

static void test_one_write_per_change_and_no_reads(void) {
    g_x = (fake_expander_t){.output = 0x00, .input = 0x5A};
    expander_t e;
    if (!check_eq((uintmax_t)expander_init(&e, &kBus, 0x20), (uintmax_t)GPIO_OK, __LINE__)) return;
    gpio_port_t *p = &e.base;
    g_x.reads = 0;
    check_eq((uintmax_t)p->ops->set(p, 0x03), (uintmax_t)GPIO_OK, __LINE__);
    check_eq((uintmax_t)p->ops->clear(p, 0x01), (uintmax_t)GPIO_OK, __LINE__);
    check_eq((uintmax_t)p->ops->toggle(p, 0x82), (uintmax_t)GPIO_OK, __LINE__);
    check_eq((uintmax_t)g_x.output, 0x80, __LINE__);
    check_eq((uintmax_t)g_x.writes, 3u, __LINE__);
    /* outputs come from the shadow, never from the chip */
    check_eq((uintmax_t)g_x.reads, 0u, __LINE__);
    check_eq((uintmax_t)p->ops->set(p, 0x80), (uintmax_t)GPIO_OK, __LINE__); /* already set */
    check_eq((uintmax_t)p->ops->clear(p, 0x01), (uintmax_t)GPIO_OK, __LINE__); /* already clear */
    check_eq((uintmax_t)g_x.writes, 3u, __LINE__);
    uint32_t levels = 0;
    check_eq((uintmax_t)p->ops->read(p, &levels), (uintmax_t)GPIO_OK, __LINE__);
    check_eq((uintmax_t)levels, 0x5Au, __LINE__); /* INPUT, not OUTPUT */
}

static void test_errors(void) {
    g_x = (fake_expander_t){.output = 0x00};
    expander_t e;
    if (!check_eq((uintmax_t)expander_init(&e, &kBus, 0x20), (uintmax_t)GPIO_OK, __LINE__)) return;
    gpio_port_t *p = &e.base;
    check_eq((uintmax_t)p->ops->set(p, 0x100), (uintmax_t)GPIO_EINVAL, __LINE__);
    check_eq((uintmax_t)g_x.writes, 0u, __LINE__);
    g_x.fail = true;
    check_eq((uintmax_t)p->ops->set(p, 0x01), (uintmax_t)GPIO_EIO, __LINE__);
    check_eq((uintmax_t)e.out_shadow, 0x00, __LINE__); /* still matches the chip */
    uint32_t levels = 99;
    check_eq((uintmax_t)p->ops->read(p, &levels), (uintmax_t)GPIO_EIO, __LINE__);
    check_eq((uintmax_t)levels, 99u, __LINE__);
    g_x.fail = false;
    check_eq((uintmax_t)p->ops->set(p, 0x01), (uintmax_t)GPIO_OK, __LINE__);
    check_eq((uintmax_t)g_x.output, 0x01, __LINE__);
}

int main(void) {
    run("same application code on both backends", test_same_application_code_on_both_backends);
    run("init reads the latch once", test_init_reads_the_latch_once);
    run("one write per change and no reads", test_one_write_per_change_and_no_reads);
    run("errors", test_errors);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
