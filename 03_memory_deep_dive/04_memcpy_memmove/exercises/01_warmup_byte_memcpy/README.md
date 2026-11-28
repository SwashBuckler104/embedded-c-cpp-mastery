# 01 · Warm-up · `memcpy`, one byte at a time

**Type:** implement · **Time:** 5-10 min

```c
void *my_memcpy(void *restrict dst, const void *restrict src, size_t n);  /* returns dst */
```

## Constraints
- No library calls. Copy through `unsigned char` pointers.
- `n == 0` touches nothing (and `dst`/`src` may then be any valid or one-past-the-end pointer).
- The ranges never overlap (that's the contract `restrict` states).

<details><summary>Hint 1</summary>

`void *` has no element size, so you can't do arithmetic on it in standard C. Convert to
`unsigned char *` first.
</details>
<details><summary>Hint 2</summary>

`while (n--) *d++ = *s++;`
</details>
<details><summary>Hint 3</summary>

Return the *original* `dst`, not the advanced pointer.
</details>
