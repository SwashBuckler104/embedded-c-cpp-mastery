# 04 · Core · Compute a buffer size without overflow

**Type:** implement · **Time:** 20 min

A log recorder allocates storage for `count` records of `record_size` bytes plus a fixed
`header` (all values come from a configuration file, so treat them as untrusted). The classic
bug is `count * record_size + header` wrapping around to a small number: the allocation
succeeds, and the copy that follows overruns it. That exact pattern has caused many real
vulnerabilities.

```c
/* Returns true and stores the total in *out if it fits in size_t.
 * Returns false (and leaves *out unchanged) if any step would overflow. */
bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out);
```

## Constraints
- Unsigned overflow is not UB, but it is still wrong here: detect it.
- Don't use `__builtin_mul_overflow` or a wider integer type. Use division and subtraction.
- `count == 0` or `record_size == 0` is valid (the total is just `header`).

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

`a * b` overflows exactly when `b != 0 && a > SIZE_MAX / b`.
</details>
<details><summary>Hint 2</summary>

`x + h` overflows exactly when `x > SIZE_MAX - h`.
</details>
<details><summary>Hint 3</summary>

Check the multiply first, then the add on the product. `calloc(count, size)` does the
multiply check for you, which is one good reason to prefer it over `malloc(count * size)`.
</details>
