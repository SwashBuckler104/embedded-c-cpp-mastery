# 02 · Warm-up · Write safe utility macros

**Type:** implement · **Time:** 15 min

Every firmware codebase has a `util.h` with a handful of macros. Write them correctly in
[`exercise/util.h`](exercise/util.h): fully parenthesised, usable in any expression context, and
with each argument evaluated at most once where the README says so.

```c
#define BIT(n)            /* unsigned mask with bit n set, n in 0..31 */
#define ARRAY_LEN(a)      /* element count of a true array */
#define SET_BITS(reg, m)  /* reg |= m, usable as one statement: if (x) SET_BITS(r, m); else ... */
#define CLEAR_BITS(reg, m)/* reg &= ~m, same rules */
#define IS_POW2(x)        /* 1 if x is a power of two (x > 0), else 0 */
#define ROUND_UP(x, a)    /* round x up to a multiple of a, a a power of two */
static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi);  /* each argument once */
```

## Constraints
- `BIT(n)` must give an `unsigned` result (so `BIT(31)` is valid), and work for `BIT(i + 1)`.
- `SET_BITS` and `CLEAR_BITS` evaluate `reg` exactly once, and work as the body of an
  unbraced `if` followed by `else`.
- `clamp_u32` is a `static inline` function, not a macro, so its arguments are evaluated once.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

`#define BIT(n) (1u << (n))`. The parentheses around `n` matter for `BIT(i + 1)`, and the outer
ones for `~BIT(3)`.
</details>
<details><summary>Hint 2</summary>

`((reg) |= (m))` is a single expression, so it's already safe as a statement and evaluates
`reg` once. The `do { } while (0)` idiom is for macros that need several statements.
</details>
<details><summary>Hint 3</summary>

`IS_POW2(x)`: `((x) != 0 && ((x) & ((x) - 1)) == 0)`. That uses `x` three times, so state in the
header that the argument must have no side effects (or make it an inline function too).
</details>
