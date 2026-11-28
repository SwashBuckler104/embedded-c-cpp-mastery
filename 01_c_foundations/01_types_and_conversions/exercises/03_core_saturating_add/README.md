# 03 · Core · Saturating addition without overflow

**Type:** implement · **Time:** 20 min

Control loops add error terms, integrator states and sensor offsets. When a sum would overflow,
wrapping from +32767 to -32768 turns "full throttle forward" into "full throttle reverse".
Saturating arithmetic clamps to the type's limits instead. DSP instruction sets (and Cortex-M4
`QADD`) do this in hardware. Write the portable C versions.

```c
uint16_t sat_add_u16(uint16_t a, uint16_t b);
int16_t  sat_add_i16(int16_t a, int16_t b);
int32_t  sat_add_i32(int32_t a, int32_t b);   /* no 64-bit types allowed */
```

## Constraints
- No undefined behaviour for any input: in particular, never let a signed `int32_t` addition
  overflow (UBSan checks this).
- `sat_add_i32` must not use `int64_t` or any wider type. The 16-bit versions may use `int`.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

For the 16-bit versions, promotion helps: `a + b` is computed in `int`, which can't overflow
for 16-bit operands. Compare the `int` result against the limits, then cast.
</details>
<details><summary>Hint 2</summary>

For `int32_t`, test *before* adding. Overflow is only possible when both have the same sign:
`b > 0 && a > INT32_MAX - b` or `b < 0 && a < INT32_MIN - b`.
</details>
<details><summary>Hint 3</summary>

GCC and Clang also offer `__builtin_add_overflow(a, b, &r)`, which compiles to an add plus a
flag check. Know it exists, but be able to write the portable form.
</details>
