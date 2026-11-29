#ifndef TSENS_API_H
#define TSENS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TS_OK 0
#define TS_EIO (-5)
#define TS_ENODEV (-19)
#define TS_EINVAL (-22)

#define TSENS_REG_TEMP 0x00u
#define TSENS_REG_T_HIGH 0x03u
#define TSENS_REG_ID 0x0Fu
#define TSENS_ID 0x0075u

typedef struct {
    int (*write_read)(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx, size_t nrx);
    void *self;
} i2c_bus_t;

typedef struct {
    const i2c_bus_t *bus;
    uint8_t addr;
    bool ready;
} tsens_t;

int tsens_init(tsens_t *s, const i2c_bus_t *bus, uint8_t addr);
int tsens_read_mc(tsens_t *s, int32_t *milli_c);
int tsens_set_high_mc(tsens_t *s, int32_t milli_c);
#endif
