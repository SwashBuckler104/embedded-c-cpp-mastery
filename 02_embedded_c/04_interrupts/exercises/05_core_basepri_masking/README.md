# 05 · Core · Mask by priority with BASEPRI

**Type:** implement · **Time:** 25 min

`PRIMASK` masks every configurable interrupt. `BASEPRI` masks only those whose priority value is
**at or numerically above** a threshold, so urgent interrupts (motor commutation, safety
shutdown) keep running inside a critical section. That's exactly how FreeRTOS implements
`taskENTER_CRITICAL()` on Cortex-M3/M4 with `configMAX_SYSCALL_INTERRUPT_PRIORITY`.

Simulate the rules on a struct standing in for the core's mask registers:

```c
typedef struct { uint8_t basepri; uint8_t primask; } core_mask_t;

uint8_t prio_byte(uint32_t level, uint32_t bits);        /* level 0..2^bits-1 -> IPR/BASEPRI byte */
bool    irq_is_masked(const core_mask_t *c, uint8_t irq_prio_byte);
uint8_t basepri_raise(core_mask_t *c, uint8_t threshold); /* BASEPRI_MAX semantics; returns the old value */
void    basepri_restore(core_mask_t *c, uint8_t old);
```

The architecture's rules:
- `PRIMASK = 1` masks all configurable interrupts.
- `BASEPRI = 0` masks nothing. Any other value masks interrupts with priority byte `>= BASEPRI`.
- Writing through `BASEPRI_MAX` only ever *raises* the masking: the write takes effect only if
  the new value is non-zero and either `BASEPRI` is 0 or the new value is numerically lower.
  That makes nested critical sections safe without comparing values in software.

<details><summary>Hint 1</summary>

`prio_byte` is `level << (8 - bits)`, as in exercise 02.
</details>
<details><summary>Hint 2</summary>

`irq_is_masked`: `c->primask || (c->basepri != 0 && prio >= c->basepri)`.
</details>
<details><summary>Hint 3</summary>

`basepri_raise`: remember the old value, then apply the BASEPRI_MAX condition. Restore writes the
plain register (BASEPRI, not BASEPRI_MAX), which can lower or clear the masking.
</details>
