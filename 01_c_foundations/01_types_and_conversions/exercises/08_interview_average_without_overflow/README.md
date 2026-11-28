# 08 · Interview · Average two integers without overflow

**Type:** implement · **Time:** 15-25 min

"Write a function that returns the average of two integers." The obvious `(a + b) / 2`
overflows when both are large. That exact bug sat in a widely used binary-search
implementation for years. Write three versions, all **without** any type wider than the
inputs (no `uint64_t`, no `int64_t`, no `long`):

```c
uint32_t avg_u32(uint32_t a, uint32_t b);   /* floor((a + b) / 2) */
size_t   midpoint(size_t lo, size_t hi);    /* lo <= hi: floor((lo + hi) / 2) */
int32_t  avg_i32(int32_t a, int32_t b);     /* exact (a + b) / 2 truncated toward zero,
                                               i.e. what (a + b) / 2 gives if it could not overflow */
```

## Constraints
- Correct for every input, including `UINT32_MAX`, `SIZE_MAX`, `INT32_MIN` and `INT32_MAX`.
- No undefined behaviour (UBSan checks signed overflow).

**Expected complexity:** O(1).

## Follow-ups the interviewer may ask
- Why `lo + (hi - lo) / 2` rather than `(lo + hi) / 2` in a binary search?
- `(a & b) + ((a ^ b) >> 1)` is another floor average for unsigned values. Why does it work?
- C++20 has `std::midpoint`. What does it return for `midpoint(1, 4)` vs `midpoint(4, 1)`?

<details><summary>Hint 1</summary>

For unsigned values with `lo <= hi`, `hi - lo` can't wrap, and `lo + (hi - lo) / 2` never
exceeds `hi`. For `avg_u32` you don't know which is larger, so order them first, or use the
bitwise identity: `a + b == 2 * (a & b) + (a ^ b)`.
</details>
<details><summary>Hint 2</summary>

For `avg_i32`: if the signs differ, `a + b` can't overflow, so compute it directly.
</details>
<details><summary>Hint 3</summary>

If the signs match, use `a / 2 + b / 2 + (a % 2 + b % 2) / 2`. Each `x % 2` is 0 or ±1 with the
sign of `x`, so the last term restores the lost halves, and C's truncating division gives
exactly the truncated result. Try `-3, -4` and `3, 4` by hand.
</details>
