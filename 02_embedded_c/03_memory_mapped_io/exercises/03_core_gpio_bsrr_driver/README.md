# 03 · Core · A GPIO driver that never read-modify-writes the output register

**Type:** implement · **Time:** 25-30 min

An STM32-style GPIO port has an output data register `ODR` and a write-only bit set/reset
register `BSRR`: writing bit `n` (0-15) sets pin `n`, and writing bit `n + 16` resets it. Bits
written as 0 change nothing. One `BSRR` write changes any number of pins *atomically*: no
read-modify-write, so an interrupt that drives other pins of the same port can never be undone.

```c
typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR;   /* 0x00-0x0C */
    volatile const uint32_t IDR;                       /* 0x10 input */
    volatile uint32_t ODR;                             /* 0x14 output */
    volatile uint32_t BSRR;                            /* 0x18 write-only set/reset */
} gpio_regs_t;

void gpio_set(gpio_regs_t *g, uint16_t pins);                    /* drive pins high */
void gpio_clear(gpio_regs_t *g, uint16_t pins);                  /* drive pins low */
void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value); /* pins in mask take value's bits */
void gpio_toggle(gpio_regs_t *g, uint16_t pins);                 /* invert pins */
bool gpio_read_input(const gpio_regs_t *g, unsigned pin);
```

Access registers **only** through `mmio_read` and `mmio_write` (declared in [`api.h`](api.h)). The
test implements them to behave like the hardware (a `BSRR` write updates `ODR`, a direct write to
`ODR` is recorded as a violation) and to count accesses.

## Constraints
- Every function that changes outputs performs **exactly one** `mmio_write`, to `BSRR`.
- `gpio_set`, `gpio_clear` and `gpio_write_masked` don't read any register.
- `gpio_toggle` may read `ODR` once (it needs the current levels), then makes one `BSRR` write.
- Never write `ODR` directly.

<details><summary>Hint 1</summary>

Set: `BSRR = pins`. Clear: `BSRR = (uint32_t)pins << 16`.
</details>
<details><summary>Hint 2</summary>

Masked write in one go: set the mask bits that should be 1, and reset the mask bits that should be
0: `((uint32_t)(mask & ~value) << 16) | (mask & value)`.
</details>
<details><summary>Hint 3</summary>

Toggle: read `ODR`, and for the selected pins set those that are low and reset those that are high.
If both a set and a reset bit are written for the same pin, the set wins on STM32, so build the
word carefully.
</details>
