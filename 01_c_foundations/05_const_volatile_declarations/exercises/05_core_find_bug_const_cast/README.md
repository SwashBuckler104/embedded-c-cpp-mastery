# 05 · Core · Find the bug: casting away const

**Type:** find the bug · **Time:** 10 min

`to_upper_copy` should copy `src` into `dst`, upper-casing ASCII letters, and must leave `src`
untouched. With a string literal argument it crashes with `SIGSEGV`. With a caller's buffer it
corrupts the caller's data. Fix [`exercise.c`](exercise.c).

```c
/* Copy src into dst (dst_size includes room for the NUL), upper-casing a-z.
 * Truncates if needed; dst is always NUL-terminated when dst_size > 0.
 * Returns the number of characters written (excluding the NUL). */
size_t to_upper_copy(const char *src, char *dst, size_t dst_size);
```

## Why it crashes
String literals live in `.rodata`. On Linux that's a read-only page, and on an MCU it's flash.
The `const` in the signature was a promise, and the cast `(char *)src` broke it. Writing to an
object that was *defined* `const` is undefined behaviour. Here the MMU turns it into a crash.
On a Cortex-M without an MPU, writing to flash typically faults on the bus or is silently
ignored.

<details><summary>Hint 1</summary>

Any time you see `(char *)` applied to a `const char *`, ask why the cast was needed.
</details>
<details><summary>Hint 2</summary>

Transform each character as you copy it. You never need to modify `src`.
</details>
<details><summary>Hint 3</summary>

`toupper` takes an `int` that must be representable as `unsigned char` (or `EOF`). Cast
`(unsigned char)c` first, or just test `c >= 'a' && c <= 'z'`.
</details>
