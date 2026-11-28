# 03 · Core · Align up, align down

**Type:** implement · **Time:** 15 min

Allocators, DMA descriptors, flash page writes and MPU regions all need addresses and sizes
rounded to a power-of-two boundary.

```c
/* `align` is a power of two (1, 2, 4, ... 2^31). */
uintptr_t align_down(uintptr_t x, uintptr_t align);
uintptr_t align_up(uintptr_t x, uintptr_t align);   /* returns 0 if the result would overflow */
bool      is_aligned(uintptr_t x, uintptr_t align);
/* Bytes to add to x to reach the next boundary (0 if already aligned). */
uintptr_t align_padding(uintptr_t x, uintptr_t align);
```

## Constraints
- No division or modulo: use masks.
- Detect overflow in `align_up`: `align_up(UINTPTR_MAX - 2, 16)` can't be represented.

<details><summary>Hint 1</summary>

For a power-of-two `a`, `a - 1` is a mask of the low bits. `x & ~(a - 1)` drops them.
</details>
<details><summary>Hint 2</summary>

`align_up(x) = align_down(x + a - 1)`. That addition is where the overflow can happen.
</details>
<details><summary>Hint 3</summary>

Padding is `(a - (x & (a - 1))) & (a - 1)`, or `(0 - x) & (a - 1)` with unsigned wrap-around.
</details>
