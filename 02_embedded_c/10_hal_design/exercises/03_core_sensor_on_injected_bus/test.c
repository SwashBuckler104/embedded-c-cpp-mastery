#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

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

TEST(init_checks_the_id) {
    tsens_t s;
    reset_dev();
    CHECK_EQ(tsens_init(&s, &kBus, 0x48), TS_OK);
    CHECK(s.ready);
    CHECK(g_dev.transactions >= 1u);
    g_dev.regs[TSENS_REG_ID] = 0x0042;
    CHECK_EQ(tsens_init(&s, &kBus, 0x48), TS_ENODEV);
    CHECK(!s.ready);
    reset_dev();
    CHECK_EQ(tsens_init(&s, &kBus, 0x49), TS_EIO); /* nobody at that address */
    CHECK_EQ(tsens_init(NULL, &kBus, 0x48), TS_EINVAL);
}

TEST(temperature_conversion) {
    tsens_t s;
    reset_dev();
    REQUIRE_EQ(tsens_init(&s, &kBus, 0x48), TS_OK);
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
        CHECK_EQ(tsens_read_mc(&s, &mc), TS_OK);
        CHECK_EQ(mc, cases[i].mc);
    }
}

TEST(errors_leave_the_output_alone) {
    tsens_t s;
    reset_dev();
    REQUIRE_EQ(tsens_init(&s, &kBus, 0x48), TS_OK);
    int32_t mc = 777;
    g_dev.fail = true;
    CHECK_EQ(tsens_read_mc(&s, &mc), TS_EIO);
    CHECK_EQ(mc, 777);
    tsens_t never = {&kBus, 0x48, false};
    CHECK_EQ(tsens_read_mc(&never, &mc), TS_EINVAL);
    CHECK_EQ(tsens_set_high_mc(&never, 1000), TS_EINVAL);
    CHECK_EQ(mc, 777);
}

TEST(alert_threshold) {
    tsens_t s;
    reset_dev();
    REQUIRE_EQ(tsens_init(&s, &kBus, 0x48), TS_OK);
    const struct {
        int32_t mc;
        uint16_t raw;
    } cases[] = {
        {80000, 0x5000}, {-10000, 0xF600}, {100, 0x0020},   {-31, 0x0000},
        {-32, 0xFFF0},   {200000, 0x7FF0}, {-200000, 0x8000}, {31, 0x0000},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        CHECK_EQ(tsens_set_high_mc(&s, cases[i].mc), TS_OK);
        CHECK_EQ(g_dev.regs[TSENS_REG_T_HIGH], cases[i].raw);
    }
    g_dev.fail = true;
    CHECK_EQ(tsens_set_high_mc(&s, 1000), TS_EIO);
}
