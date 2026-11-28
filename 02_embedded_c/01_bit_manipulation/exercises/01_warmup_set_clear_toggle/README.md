# 01 · Warm-up · Set, clear, toggle, test

**Type:** implement · **Time:** 5 min

Write the four single-bit operations on a 32-bit register value. `n` is in `0..31`.

```c
uint32_t bit_set(uint32_t reg, unsigned n);
uint32_t bit_clear(uint32_t reg, unsigned n);
uint32_t bit_toggle(uint32_t reg, unsigned n);
bool     bit_test(uint32_t reg, unsigned n);
```

## Constraints
- No UB for `n == 31`: use an unsigned `1u`.
- Each function is a single expression.

<details><summary>Hint 1</summary>

The mask is `1u << n`. OR sets, AND-NOT clears, XOR toggles.
</details>
<details><summary>Hint 2</summary>

`bit_test` must return exactly `true`/`false`, not the masked value. Compare with `!= 0u`.
</details>
<details><summary>Hint 3</summary>

With a plain `1`, `1 << 31` shifts into the sign bit of an `int`, which is UB in C.
</details>
