# 02 · Warm-up · `memset`

**Type:** implement · **Time:** 5-10 min

```c
void *my_memset(void *dst, int c, size_t n);   /* fills n bytes with (unsigned char)c; returns dst */
```

## Constraints
- `c` is an `int`, but only its low 8 bits are used: `my_memset(p, 0x1FF, n)` fills with `0xFF`.
- Byte loop first. Optional stretch: fill whole words after an alignment prologue, by building
  a word of repeated bytes (`0x0101010101010101 * (unsigned char)c`).

<details><summary>Hint 1</summary>

Convert once: `const unsigned char v = (unsigned char)c;`.
</details>
<details><summary>Hint 2</summary>

Why does `memset(p, 1, n)` on an `int` array not set each `int` to 1? (Every *byte* becomes
1, so each `int` becomes `0x01010101`.)
</details>
<details><summary>Hint 3</summary>

Compilers may delete a `memset` of a buffer that is never read again. To wipe secrets, use
`memset_explicit` (C23), `explicit_bzero`, or a volatile-pointer loop.
</details>
