# 07 · Interview · Integer to string (itoa) without the library

**Type:** implement · **Time:** 20 min

"Implement `itoa`." It's asked constantly because it tests digit arithmetic, buffer bounds and
the `INT32_MIN` corner case in five minutes of code. Implement a bounded version that also
supports bases 2 to 16:

```c
/* Write v in the given base (2..16, lower-case digits, '-' for negatives) into
 * buf. Returns the number of characters written (excluding '\0'), or -1 if the
 * result plus its terminator doesn't fit in `size` bytes or the base is invalid,
 * in which case buf is left unchanged. */
int i32_to_str(int32_t v, unsigned base, char *buf, size_t size);
```

## Constraints
- No `snprintf`, `sprintf` or `itoa`. No heap.
- Correct for `INT32_MIN` without undefined behaviour (`-INT32_MIN` overflows).
- Don't write anything to `buf` unless the whole result fits.

**Expected complexity:** O(number of digits).

## Follow-ups
- Why do the digits come out in reverse, and what are two ways to deal with that?
- How would you avoid the division on a Cortex-M0, which has no hardware divider?
- What changes for `uint64_t` on a 32-bit MCU?

<details><summary>Hint 1</summary>

Work with the magnitude as a `uint32_t`: `0u - (uint32_t)v` for negative `v` is defined, and
gives 2147483648 for `INT32_MIN`.
</details>
<details><summary>Hint 2</summary>

Fill a local `char tmp[33]` from the end (`v % base` gives the last digit). That's 32 binary
digits plus a sign. Then you know the length before touching `buf`.
</details>
<details><summary>Hint 3</summary>

Required size is `len + 1`. If `size < len + 1`, return -1. Otherwise `memcpy` the digits and
add the terminator.
</details>
