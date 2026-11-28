# 07 · Core · Find the bug: status flags above bit 30

**Type:** find the bug · **Time:** 10-15 min

A driver reports fault flags as bits of a 32-bit status word. It worked until someone added
`FAULT_WATCHDOG` at bit 31 and `FAULT_OVERTEMP` at bit 30. Now UBSan aborts with `left shift
of 1 by 31 places cannot be represented in type 'int'`, and the 8-bit "summary byte" also comes
out wrong. Fix [`exercise.c`](exercise.c). The flag numbers and the API in [`api.h`](api.h) are
fixed.

```c
#define FAULT_UNDERVOLT  0
#define FAULT_OVERCURR   7
#define FAULT_OVERTEMP  30
#define FAULT_WATCHDOG  31

uint32_t fault_raise(uint32_t status, unsigned fault);
uint32_t fault_clear(uint32_t status, unsigned fault);
bool     fault_active(uint32_t status, unsigned fault);
/* Low byte of the status, with the given bits (0..7) masked off. */
uint8_t  fault_summary(uint32_t status, uint8_t ignore_mask);
```

<details><summary>Hint 1</summary>

What is the type of the literal `1`? And of `1 << 31`?
</details>
<details><summary>Hint 2</summary>

In `fault_summary`, `~ignore_mask` is computed after `ignore_mask` is promoted to `int`. What
are the upper 24 bits of the result?
</details>
<details><summary>Hint 3</summary>

Use `1u << n` (or `UINT32_C(1) << n`). In the summary, mask down to 8 bits *after* the AND,
and make the final narrowing explicit.
</details>
