# 01 · Warm-up · Overflow-checked addition and subtraction

**Type:** implement · **Time:** 10 min

Implement addition and subtraction of `int32_t` that **report** overflow instead of
performing it. On overflow, return `false` and leave `*out` unchanged.

```c
bool add_i32_checked(int32_t a, int32_t b, int32_t *out);
bool sub_i32_checked(int32_t a, int32_t b, int32_t *out);
```

## Constraints
- Never evaluate an overflowing signed expression. The test runs under UBSan, which aborts
  on the first one.
- No compiler builtins and no 64-bit types. Use pre-condition tests against `INT32_MAX` and
  `INT32_MIN`.

<details><summary>Hint 1</summary>

`a + b` overflows upwards only if `b > 0` and `a > INT32_MAX - b`. Does `INT32_MAX - b` itself
overflow when `b > 0`?
</details>
<details><summary>Hint 2</summary>

Downwards: `b < 0` and `a < INT32_MIN - b`.
</details>
<details><summary>Hint 3</summary>

For subtraction, don't compute `-b`, because `-INT32_MIN` overflows. Derive the conditions
directly: `a - b` overflows upwards if `b < 0 && a > INT32_MAX + b`.
</details>
