# 03 · Core · Comparisons as values: sign, abs, clamp, count

**Type:** implement · **Time:** 20-30 min

In C, a comparison is an `int` expression worth exactly 0 or 1. That makes small branchless
helpers possible, which matters in DSP inner loops and in constant-time code where a
data-dependent branch is a timing leak. Implement:

```c
int      sign_i32(int32_t x);                     /* -1, 0 or +1 */
uint32_t abs_u32(int32_t x);                      /* |x| as unsigned: defined for INT32_MIN too */
int32_t  clamp_i32(int32_t x, int32_t lo, int32_t hi);   /* lo <= hi */
size_t   count_in_range(const int16_t *v, size_t n, int16_t lo, int16_t hi); /* lo <= v[i] <= hi */
```

## Constraints
- `sign_i32` and `count_in_range` must not contain an `if`, `?:`, `&&` or `||`: use comparison
  results as numbers.
- `abs_u32(INT32_MIN)` must return 2147483648 without undefined behaviour (`-INT32_MIN`
  overflows).
- `clamp_i32` may use any style.

**Expected complexity:** O(1) each, O(n) for `count_in_range`.

<details><summary>Hint 1</summary>

`(x > 0) - (x < 0)` is the sign.
</details>
<details><summary>Hint 2</summary>

Convert first, then negate in unsigned arithmetic: `0u - (uint32_t)x` is defined for every
value, and for negative `x` it equals |x|.
</details>
<details><summary>Hint 3</summary>

`count += (v[i] >= lo) & (v[i] <= hi);` Use `&`, not `&&`: both sides are already 0 or 1, and
`&` evaluates both without a branch.
</details>
