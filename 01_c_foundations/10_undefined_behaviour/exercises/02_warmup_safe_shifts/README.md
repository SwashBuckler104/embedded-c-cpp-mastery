# 02 · Warm-up · Shifts without undefined behaviour

**Type:** implement · **Time:** 10 min

Shifts look harmless, but three of their cases are undefined: shifting by a negative count,
shifting by a count ≥ the operand's width, and left-shifting a signed value into or past the
sign bit. Implement helpers that define every case.

```c
uint32_t bit_u32(unsigned n);              /* 1 << n for n < 32, else 0 */
uint32_t shl_u32(uint32_t v, unsigned n);  /* v << n, or 0 when n >= 32 */
uint32_t shr_u32(uint32_t v, unsigned n);  /* v >> n, or 0 when n >= 32 */
uint32_t mask_lo(unsigned width);          /* low `width` bits set, width in 0..32 (32 -> 0xFFFFFFFF) */
```

## Constraints
- Run under UBSan (`asan-ubsan` preset). Any UB aborts the test.
- `mask_lo(32)` is the classic trap: `(1u << 32) - 1` is UB.

<details><summary>Hint 1</summary>

`1 << 31` with a plain `1` is a *signed* shift into the sign bit, which is UB in C (C++20 made
it defined). Use `1u`.
</details>
<details><summary>Hint 2</summary>

Test `n >= 32` before shifting.
</details>
<details><summary>Hint 3</summary>

`mask_lo(width)`: for `width == 0` return 0, otherwise `0xFFFFFFFFu >> (32 - width)`. That shift
count is in 0..31, so it's always valid.
</details>
