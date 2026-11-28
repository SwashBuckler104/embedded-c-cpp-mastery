# 05 · Core · `strlen`, `strcpy`, `strlcpy`

**Type:** implement · **Time:** 20 min

```c
size_t my_strlen(const char *s);
char  *my_strcpy(char *restrict dst, const char *restrict src);       /* returns dst */
/* Copy at most size-1 chars and always NUL-terminate (if size > 0).
 * Returns strlen(src), so truncation happened iff the result >= size. */
size_t my_strlcpy(char *restrict dst, const char *restrict src, size_t size);
```

## Constraints
- No library calls.
- `my_strlcpy` must never write beyond `dst[size - 1]` and must read `src` only up to its NUL.
- `size == 0` writes nothing.

<details><summary>Hint 1</summary>

`strlen`: walk a pointer to the NUL and return `p - s`.
</details>
<details><summary>Hint 2</summary>

`strcpy`: `while ((*d++ = *s++) != '\0') {}` copies the terminator too.
</details>
<details><summary>Hint 3</summary>

`strlcpy`: copy while `i + 1 < size && src[i]`, write the NUL, then keep counting `src` to
return its full length. The caller compares that with `size` to detect truncation.
</details>

## Follow-ups
- Why is `strcpy` banned in many coding standards, and why isn't `strncpy` the fix? (See
  exercise 08.)
- `strlcpy` vs `snprintf(dst, size, "%s", src)`: which one is standard C? (`snprintf`.
  `strlcpy` is BSD, and joined POSIX in 2024.)
- How does glibc's `strlen` check 8 bytes at a time for a zero byte? (`(x - 0x01..01) & ~x & 0x80..80`.)
