# 07 · Interview · A robust `atoi`: parse an int32 without overflow

**Type:** implement · **Time:** 25-35 min

`atoi` has undefined behaviour on overflow and can't report errors, so every command parser
on a device ends up writing its own version. Implement a strict decimal parser.

```c
/* Accepts: optional '+' or '-', then one or more decimal digits, then the end of the string.
 * Rejects: empty strings, whitespace, junk, a lone sign, values outside int32_t.
 * On success stores the value and returns true; on failure returns false and leaves *out alone. */
bool parse_i32(const char *s, int32_t *out);
```

## Constraints
- No `strtol` or `atoi`, no 64-bit accumulator. The test runs under UBSan, so overflowing
  even once aborts.
- `"-2147483648"` must parse, and `"2147483648"` must fail.
- Leading zeros are fine (`"007"` is 7).

**Expected complexity:** O(length).

<details><summary>Hint 1</summary>

Before computing `acc * 10 + d`, check that it fits: `acc > (LIMIT - d) / 10` means overflow.
</details>
<details><summary>Hint 2</summary>

`INT32_MIN` has no positive counterpart. One trick is to accumulate *negatively* (toward
`INT32_MIN`) and flip the sign at the end for positive input. Another is to accumulate in
`uint32_t` with a limit of `2147483648u` for negative input and `2147483647u` for positive.
</details>
<details><summary>Hint 3</summary>

Convert the digit with `c - '0'` after checking `c >= '0' && c <= '9'`. Don't use `isdigit` on a
plain `char` that may be negative.
</details>

## Follow-ups
- How would you add hex (`0x`) support? Base auto-detection like `strtol`?
- What does `strtol` do on overflow (returns `LONG_MAX`/`LONG_MIN` and sets `errno` to
  `ERANGE`), and why is checking `errno` easy to get wrong?
- Implement `itoa` for `INT32_MIN` without UB. (Negating it overflows.)
