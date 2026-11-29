# 07 · Interview · One GPIO interface, two backends

**Type:** implement · **Time:** 30-40 min

"Our LEDs and enable lines moved from MCU pins to an I2C GPIO expander on the new board. Design it
so the application code doesn't change." The usual answer: a small GPIO-port interface, with one
implementation for on-chip GPIO and one for the expander.

```c
typedef struct gpio_port gpio_port_t;

typedef struct {
    int (*set)(gpio_port_t *p, uint32_t mask);
    int (*clear)(gpio_port_t *p, uint32_t mask);
    int (*toggle)(gpio_port_t *p, uint32_t mask);
    int (*read)(gpio_port_t *p, uint32_t *levels);
} gpio_ops_t;

struct gpio_port {
    const gpio_ops_t *ops;
    uint32_t valid_mask; /* pins this port has */
};
```

The on-chip backend is in the test (set/reset register writes, as in
[03 Memory-mapped I/O](../../../03_memory_mapped_io/lesson.md)). You write the expander backend.
The expander has 8 pins and 8-bit registers: `0x00` INPUT (pin levels, read-only) and `0x01`
OUTPUT (output latch). A register read writes the register number then reads 1 byte; a write sends
the register number and the value.

```c
typedef struct {
    gpio_port_t base; /* FIRST member: a gpio_port_t * to it converts back to expander_t * */
    const i2c_bus_t *bus;
    uint8_t addr;
    uint8_t out_shadow; /* last value successfully written to OUTPUT */
} expander_t;

/* Read OUTPUT once into the shadow, then fill in base (ops, valid_mask 0xFF).
 * GPIO_OK, or GPIO_EIO if the read fails. */
int expander_init(expander_t *e, const i2c_bus_t *bus, uint8_t addr);
```

The rules that separate a good answer from a working one:

- `set`, `clear` and `toggle` never read the chip: they compute the new latch value from the
  shadow and write it in **one** transaction. A read-modify-write over I2C doubles the traffic,
  and reading INPUT instead of OUTPUT would copy the level of a pin that an external load is
  pulling into the latch.
- If the new value equals the shadow, no transaction at all.
- If the write fails, the shadow keeps the old value and the call returns `GPIO_EIO`.
- A mask with bits outside `valid_mask` returns `GPIO_EINVAL` with no bus traffic.
- `read` reads INPUT.

Follow-ups: what changes if two threads share the expander? What does an I2C GPIO cost in
latency compared with an MCU pin, and which signals must therefore stay on MCU pins?

```sh
ctest --preset debug -L exercise -R gpio_two_backends --output-on-failure
```

<details><summary>Hint 1</summary>

Each op receives a `gpio_port_t *`. Because `base` is the first member, `(expander_t *)p` is a
valid conversion. When the interface isn't the first member, use a `container_of` macro built
on `offsetof`.
</details>
<details><summary>Hint 2</summary>

Write one helper, `write_latch(e, new_value)`, that skips unchanged values, writes, and updates
the shadow on success. `set`, `clear` and `toggle` then differ by one operator.
</details>
