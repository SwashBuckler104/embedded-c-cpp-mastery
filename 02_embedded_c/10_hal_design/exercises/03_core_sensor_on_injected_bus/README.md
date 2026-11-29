# 03 · Core · A sensor driver on an injected I2C bus

**Type:** implement · **Time:** 30-40 min

A driver that calls the MCU's I2C registers directly can only be tested on a board. A driver that
receives an `i2c_bus_t` (a function pointer plus its context) runs unchanged on any I2C
controller, a bit-banged bus, or a fake device in a host test, which is what the test does here.

The device, a 12-bit temperature sensor modelled on common parts, has 16-bit big-endian
registers:

| Register | Meaning |
|---|---|
| `0x00` TEMP | read-only; the temperature as a 12-bit two's-complement value in the **top** 12 bits, 0.0625 °C per LSB |
| `0x03` T_HIGH | the alert threshold, same format |
| `0x0F` ID | read-only; reads `0x0075` on this part |

A register read is one combined transaction: write the register number, then read 2 bytes. A
register write sends the register number followed by 2 data bytes (high byte first).

```c
typedef struct {
    /* 0 on success, < 0 on a bus error (NACK, timeout). ntx or nrx may be 0. */
    int (*write_read)(void *self, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx, size_t nrx);
    void *self;
} i2c_bus_t;

typedef struct { const i2c_bus_t *bus; uint8_t addr; bool ready; } tsens_t; /* caller allocates */

int tsens_init(tsens_t *s, const i2c_bus_t *bus, uint8_t addr); /* reads ID: TS_ENODEV if wrong */
int tsens_read_mc(tsens_t *s, int32_t *milli_c);    /* raw12 * 62.5, truncated toward zero */
int tsens_set_high_mc(tsens_t *s, int32_t milli_c); /* rounded to the nearest LSB (half away
                                                       from zero), clamped to the 12-bit range */
```

All three return `TS_OK` (0), `TS_EIO` on a bus error, `TS_ENODEV` for a wrong ID, or `TS_EINVAL`
for a NULL argument or a sensor that isn't initialised. A failed read leaves `*milli_c` untouched.

```sh
ctest --preset debug -L exercise -R sensor_on_injected_bus --output-on-failure
```

<details><summary>Hint 1</summary>

Assemble the register big-endian into `uint16_t`, convert it to `int16_t` (two's complement), and
divide by 16 to drop the 4 unused low bits; they're always zero, so the division is exact. Then
`raw12 * 125 / 2` gives milli-degrees truncated toward zero.
</details>
<details><summary>Hint 2</summary>

Milli-degrees to the nearest LSB: `(4 * mc + 125) / 250` for `mc >= 0`, and `(4 * mc - 125) / 250`
for negative values. Clamp to -2048..2047, then shift left by 4 in unsigned arithmetic.
</details>
