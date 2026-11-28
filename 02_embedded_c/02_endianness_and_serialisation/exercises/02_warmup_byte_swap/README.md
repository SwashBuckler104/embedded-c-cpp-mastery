# 02 · Warm-up · Byte swaps

**Type:** implement · **Time:** 10 min

```c
uint16_t bswap16(uint16_t x);
uint32_t bswap32(uint32_t x);
uint64_t bswap64(uint64_t x);
```

## Constraints
- Shifts and masks only (the test compares against `__builtin_bswap*`).
- Watch integer promotion in `bswap16`: `x << 8` happens in `int`.

<details><summary>Hint 1</summary>

`bswap16`: `(uint16_t)((x << 8) | (x >> 8))`. The cast drops the bits shifted above bit 15.
</details>
<details><summary>Hint 2</summary>

`bswap32`: move each of the four bytes to its mirror position with one mask and one shift.
</details>
<details><summary>Hint 3</summary>

`bswap64`: swap the two 32-bit halves and `bswap32` each one.
</details>

## Follow-ups
- What instruction does GCC emit for your `bswap32` at `-O2` on x86-64? On Cortex-M4? (Look
  with `objdump -d` or Compiler Explorer: `bswap`/`rev`.)
- Why do Cortex-M cores have `REV16` and `REVSH`?
