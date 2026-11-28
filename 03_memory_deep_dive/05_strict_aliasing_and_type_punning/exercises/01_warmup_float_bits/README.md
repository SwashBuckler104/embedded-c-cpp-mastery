# 01 · Warm-up · Float bits without UB

**Type:** implement · **Time:** 5-10 min

```c
uint32_t f32_to_bits(float f);
float    bits_to_f32(uint32_t u);
uint64_t f64_to_bits(double d);
/* Flip the sign by toggling bit 31 (works for NaN and +-0, unlike -f in some modes). */
float    f32_negate_bits(float f);
```

## Constraints
- No pointer casts between `float *` and `uint32_t *` (aliasing violation).
- No unions (valid in C, but use the approach that also works in C++): `memcpy`.

<details><summary>Hint 1</summary>

`uint32_t u; memcpy(&u, &f, sizeof u); return u;`
</details>
<details><summary>Hint 2</summary>

Add `_Static_assert(sizeof(float) == sizeof(uint32_t), "...")` so the code fails to compile on an
exotic platform instead of misbehaving.
</details>
<details><summary>Hint 3</summary>

Look at the `-O2` assembly: the `memcpy` disappears into a register move.
</details>
