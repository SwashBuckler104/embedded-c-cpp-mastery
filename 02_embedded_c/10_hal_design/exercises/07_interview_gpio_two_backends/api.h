#ifndef GPIO_BACKENDS_API_H
#define GPIO_BACKENDS_API_H
#include <stddef.h>
#include <stdint.h>

#define GPIO_OK 0
#define GPIO_EIO (-5)
#define GPIO_EINVAL (-22)

#define EXP_REG_INPUT 0x00u
#define EXP_REG_OUTPUT 0x01u

typedef struct {
    int (*write_read)(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx, size_t nrx);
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

int expander_init(expander_t *e, const i2c_bus_t *bus, uint8_t addr);
#endif
