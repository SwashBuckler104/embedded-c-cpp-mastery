# 07 · Interview · Read and write sensor registers over I2C

**Type:** implement · **Time:** 30-40 min

"Read N registers from an I2C sensor, starting at register `reg`." The bus-level sequence is the
interview: a write of the register address, a **repeated START** (not a STOP), a read, ACKing
every byte except the last, then STOP. And on any NACK, release the bus with a STOP.

```
 read:   S  [addr<<1 | 0] A  [reg] A  Sr  [addr<<1 | 1] A  [d0] A  [d1] A ... [dn-1] N  P
 write:  S  [addr<<1 | 0] A  [reg] A  [value] A  P
         S = START, Sr = repeated START, P = STOP, A = ACK, N = NACK (sent by the master)
```

The bus primitives are provided by the test, which simulates a sensor at a 7-bit address and
checks the protocol:

```c
void    i2c_start(void);           /* START, or a repeated START if the bus is already ours */
void    i2c_stop(void);
bool    i2c_write_byte(uint8_t b); /* returns true if the slave ACKed */
uint8_t i2c_read_byte(bool ack);   /* ack = true to ask for more, false (NACK) on the last byte */

int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n);  /* 0, or an error below */
int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value);
enum { I2C_OK = 0, I2C_NACK_ADDR = -1, I2C_NACK_DATA = -2, I2C_BAD_ARG = -3 };
```

## Rules
- Every transaction that started ends with exactly one STOP, including after a NACK.
- `n == 0`, `addr7 > 0x7F` and a NULL `out` with `n > 0` are `I2C_BAD_ARG` (no bus activity).
- A NACK on an address byte is `I2C_NACK_ADDR`. A NACK on the register or data byte is
  `I2C_NACK_DATA`.

## Follow-ups
- Why a repeated START rather than STOP + START? (Another master could grab the bus, and some
  devices reset their register pointer on STOP.)
- What is clock stretching, and how would a bit-banged master handle it?
- How do you recover a bus where a slave holds SDA low after a reset? (Clock out up to 9 pulses on
  SCL, then STOP.)

<details><summary>Hint 1</summary>

Write a helper that sends the START and an address byte, and issues the STOP itself if the
address is NACKed.
</details>
<details><summary>Hint 2</summary>

Read loop: `out[i] = i2c_read_byte(i + 1 < n);`, so only the last byte is NACKed.
</details>
<details><summary>Hint 3</summary>

Use a single exit path for errors after the START (`goto fail;` or a small helper), so the STOP
can't be forgotten.
</details>
