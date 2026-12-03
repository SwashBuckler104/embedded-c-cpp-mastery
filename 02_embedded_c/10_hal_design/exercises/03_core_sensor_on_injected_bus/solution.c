/*
 * Solution 03 - A sensor driver on an injected I2C bus
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TS_OK 0
#define TS_EIO (-5)
#define TS_ENODEV (-19)
#define TS_EINVAL (-22)

#define TSENS_REG_TEMP 0x00u
#define TSENS_REG_T_HIGH 0x03u
#define TSENS_REG_ID 0x0Fu
#define TSENS_ID 0x0075u

typedef struct {
    int (*write_read)(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx,
                      size_t nrx);
    void *self;
} i2c_bus_t;

typedef struct {
    const i2c_bus_t *bus;
    uint8_t addr;
    bool ready;
} tsens_t;

/* ===================== SOLUTION ===================== */

static int read_reg(const tsens_t *s, uint8_t reg, uint16_t *value) {
    uint8_t rx[2];
    if (s->bus->write_read(s->bus->self, s->addr, &reg, 1, rx, 2) != 0) {
        return TS_EIO;
    }
    *value = (uint16_t)((unsigned)rx[0] << 8 | rx[1]);
    return TS_OK;
}

static int write_reg(const tsens_t *s, uint8_t reg, uint16_t value) {
    const uint8_t tx[3] = {reg, (uint8_t)(value >> 8), (uint8_t)value};
    return s->bus->write_read(s->bus->self, s->addr, tx, sizeof tx, NULL, 0) == 0 ? TS_OK : TS_EIO;
}

int tsens_init(tsens_t *s, const i2c_bus_t *bus, uint8_t addr) {
    if (s == NULL || bus == NULL || bus->write_read == NULL) {
        return TS_EINVAL;
    }
    *s = (tsens_t){bus, addr, false};
    uint16_t id = 0;
    const int rc = read_reg(s, TSENS_REG_ID, &id);
    if (rc != TS_OK) {
        return rc;
    }
    if (id != TSENS_ID) {
        return TS_ENODEV;
    }
    s->ready = true;
    return TS_OK;
}

int tsens_read_mc(tsens_t *s, int32_t *milli_c) {
    if (s == NULL || milli_c == NULL || !s->ready) {
        return TS_EINVAL;
    }
    uint16_t raw = 0;
    const int rc = read_reg(s, TSENS_REG_TEMP, &raw);
    if (rc != TS_OK) {
        return rc;
    }
    const int32_t raw12 = (int16_t)raw / 16; /* exact: the low 4 bits are always 0 */
    *milli_c = raw12 * 125 / 2;
    return TS_OK;
}

int tsens_set_high_mc(tsens_t *s, int32_t milli_c) {
    if (s == NULL || !s->ready) {
        return TS_EINVAL;
    }
    const int64_t mc4 = 4 * (int64_t)milli_c;
    int64_t raw12 = (mc4 >= 0 ? mc4 + 125 : mc4 - 125) / 250;
    if (raw12 > 2047) {
        raw12 = 2047;
    } else if (raw12 < -2048) {
        raw12 = -2048;
    }
    const uint16_t reg = (uint16_t)((uint32_t)raw12 << 4); /* two's complement bits, top 12 */
    return write_reg(s, TSENS_REG_T_HIGH, reg);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

/* A fake device on a fake bus: 16 big-endian registers at address 0x48. */
typedef struct {
    uint16_t regs[16];
    uint8_t address;
    bool fail;
    unsigned transactions;
} fake_dev_t;

static int fake_write_read(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx,
                           size_t nrx) {
    fake_dev_t *d = self;
    d->transactions++;
    if (d->fail || addr != d->address || ntx < 1u || tx[0] > 15u) {
        return -1; /* NACK */
    }
    const uint8_t reg = tx[0];
    if (ntx == 3u) {
        if (reg == TSENS_REG_TEMP || reg == TSENS_REG_ID) {
            return -1; /* read-only */
        }
        d->regs[reg] = (uint16_t)((unsigned)tx[1] << 8 | tx[2]);
    } else if (ntx != 1u) {
        return -1;
    }
    if (nrx == 2u) {
        rx[0] = (uint8_t)(d->regs[reg] >> 8);
        rx[1] = (uint8_t)d->regs[reg];
    } else if (nrx != 0u) {
        return -1;
    }
    return 0;
}

static fake_dev_t g_dev;
static const i2c_bus_t kBus = {fake_write_read, &g_dev};

static void reset_dev(void) {
    g_dev = (fake_dev_t){.address = 0x48};
    g_dev.regs[TSENS_REG_ID] = TSENS_ID;
}

static void test_init_checks_the_id(void) {
    tsens_t s;
    reset_dev();
    check_eq((uintmax_t)tsens_init(&s, &kBus, 0x48), (uintmax_t)TS_OK, __LINE__);
    check(s.ready, __LINE__);
    check(g_dev.transactions >= 1u, __LINE__);
    g_dev.regs[TSENS_REG_ID] = 0x0042;
    check_eq((uintmax_t)tsens_init(&s, &kBus, 0x48), (uintmax_t)TS_ENODEV, __LINE__);
    check(!s.ready, __LINE__);
    reset_dev();
    /* nobody at that address */
    check_eq((uintmax_t)tsens_init(&s, &kBus, 0x49), (uintmax_t)TS_EIO, __LINE__);
    check_eq((uintmax_t)tsens_init(NULL, &kBus, 0x48), (uintmax_t)TS_EINVAL, __LINE__);
}

static void test_temperature_conversion(void) {
    tsens_t s;
    reset_dev();
    if (!check_eq((uintmax_t)tsens_init(&s, &kBus, 0x48), (uintmax_t)TS_OK, __LINE__)) return;
    const struct {
        uint16_t raw;
        int32_t mc;
    } cases[] = {
        {0x1900, 25000}, {0xE700, -25000}, {0x0010, 62},     {0xFFF0, -62},
        {0x7FF0, 127937}, {0x8000, -128000}, {0x0000, 0},    {0x0190, 1562},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        g_dev.regs[TSENS_REG_TEMP] = cases[i].raw;
        int32_t mc = 1;
        check_eq((uintmax_t)tsens_read_mc(&s, &mc), (uintmax_t)TS_OK, __LINE__);
        check_eq((uintmax_t)mc, (uintmax_t)cases[i].mc, __LINE__);
    }
}

static void test_errors_leave_the_output_alone(void) {
    tsens_t s;
    reset_dev();
    if (!check_eq((uintmax_t)tsens_init(&s, &kBus, 0x48), (uintmax_t)TS_OK, __LINE__)) return;
    int32_t mc = 777;
    g_dev.fail = true;
    check_eq((uintmax_t)tsens_read_mc(&s, &mc), (uintmax_t)TS_EIO, __LINE__);
    check_eq((uintmax_t)mc, 777, __LINE__);
    tsens_t never = {&kBus, 0x48, false};
    check_eq((uintmax_t)tsens_read_mc(&never, &mc), (uintmax_t)TS_EINVAL, __LINE__);
    check_eq((uintmax_t)tsens_set_high_mc(&never, 1000), (uintmax_t)TS_EINVAL, __LINE__);
    check_eq((uintmax_t)mc, 777, __LINE__);
}

static void test_alert_threshold(void) {
    tsens_t s;
    reset_dev();
    if (!check_eq((uintmax_t)tsens_init(&s, &kBus, 0x48), (uintmax_t)TS_OK, __LINE__)) return;
    const struct {
        int32_t mc;
        uint16_t raw;
    } cases[] = {
        {80000, 0x5000}, {-10000, 0xF600}, {100, 0x0020},   {-31, 0x0000},
        {-32, 0xFFF0},   {200000, 0x7FF0}, {-200000, 0x8000}, {31, 0x0000},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        check_eq((uintmax_t)tsens_set_high_mc(&s, cases[i].mc), (uintmax_t)TS_OK, __LINE__);
        check_eq((uintmax_t)g_dev.regs[TSENS_REG_T_HIGH], (uintmax_t)cases[i].raw, __LINE__);
    }
    g_dev.fail = true;
    check_eq((uintmax_t)tsens_set_high_mc(&s, 1000), (uintmax_t)TS_EIO, __LINE__);
}

int main(void) {
    run("init checks the id", test_init_checks_the_id);
    run("temperature conversion", test_temperature_conversion);
    run("errors leave the output alone", test_errors_leave_the_output_alone);
    run("alert threshold", test_alert_threshold);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
