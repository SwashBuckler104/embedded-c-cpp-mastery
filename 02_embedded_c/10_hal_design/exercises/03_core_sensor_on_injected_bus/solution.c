#include "api.h"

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
