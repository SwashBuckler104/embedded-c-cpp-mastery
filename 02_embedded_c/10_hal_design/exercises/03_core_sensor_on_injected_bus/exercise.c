#include "api.h"

int tsens_init(tsens_t *s, const i2c_bus_t *bus, uint8_t addr) {
    /* TODO: read and check the ID register */
    if (s == NULL) {
        return TS_EINVAL;
    }
    s->bus = bus;
    s->addr = addr;
    s->ready = true;
    return TS_OK;
}

int tsens_read_mc(tsens_t *s, int32_t *milli_c) {
    /* TODO */
    (void)s;
    *milli_c = 0;
    return TS_OK;
}

int tsens_set_high_mc(tsens_t *s, int32_t milli_c) {
    /* TODO */
    (void)s;
    (void)milli_c;
    return TS_OK;
}
