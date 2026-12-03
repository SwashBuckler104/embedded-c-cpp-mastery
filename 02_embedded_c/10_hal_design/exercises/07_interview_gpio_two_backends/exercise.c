/*
 * Exercise 07 - interview (30-40 min) - One GPIO interface, two backends
 *
 * "Our LEDs and enable lines moved from MCU pins to an I2C GPIO expander on the new board.
 * Design it so the application code doesn't change." The usual answer: a small GPIO-port
 * interface, with one implementation for on-chip GPIO and one for the expander.
 *
 *     typedef struct gpio_port gpio_port_t;
 *
 *     typedef struct {
 *         int (*set)(gpio_port_t *p, uint32_t mask);
 *         int (*clear)(gpio_port_t *p, uint32_t mask);
 *         int (*toggle)(gpio_port_t *p, uint32_t mask);
 *         int (*read)(gpio_port_t *p, uint32_t *levels);
 *     } gpio_ops_t;
 *
 *     struct gpio_port {
 *         const gpio_ops_t *ops;
 *         uint32_t valid_mask; // pins this port has
 *     };
 *
 * The on-chip backend is in the checks (set/reset register writes, as in 03 Memory-mapped I/O).
 * You write the expander backend. The expander has 8 pins and 8-bit registers: 0x00 INPUT (pin
 * levels, read-only) and 0x01 OUTPUT (output latch). A register read writes the register number
 * then reads 1 byte; a write sends the register number and the value.
 *
 *     typedef struct {
 *         gpio_port_t base; // FIRST member: a gpio_port_t * to it converts back to expander_t *
 *         const i2c_bus_t *bus;
 *         uint8_t addr;
 *         uint8_t out_shadow; // last value successfully written to OUTPUT
 *     } expander_t;
 *
 *     // Read OUTPUT once into the shadow, then fill in base (ops, valid_mask 0xFF).
 *     // GPIO_OK, or GPIO_EIO if the read fails.
 *     int expander_init(expander_t *e, const i2c_bus_t *bus, uint8_t addr);
 *
 * The rules that separate a good answer from a working one:
 *
 * - set, clear and toggle never read the chip: they compute the new latch value from the shadow
 *   and write it in one transaction. A read-modify-write over I2C doubles the traffic, and
 *   reading INPUT instead of OUTPUT would copy the level of a pin that an external load is
 *   pulling into the latch.
 * - If the new value equals the shadow, no transaction at all.
 * - If the write fails, the shadow keeps the old value and the call returns GPIO_EIO.
 * - A mask with bits outside valid_mask returns GPIO_EINVAL with no bus traffic.
 * - read reads INPUT.
 *
 * Follow-ups: what changes if two threads share the expander? What does an I2C GPIO cost in
 * latency compared with an MCU pin, and which signals must therefore stay on MCU pins?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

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

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Each op receives a gpio_port_t *. Because base is the first member, (expander_t *)p is a
 *    valid conversion. When the interface isn't the first member, use a container_of macro built
 *    on offsetof.
 *
 * 2. Write one helper, write_latch(e, new_value), that skips unchanged values, writes, and updates
 *    the shadow on success. set, clear and toggle then differ by one operator.
 */
