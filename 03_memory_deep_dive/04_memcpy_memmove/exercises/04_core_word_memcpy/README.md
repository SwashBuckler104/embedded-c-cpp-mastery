# 04 · Core · A word-at-a-time `memcpy`

**Type:** implement · **Time:** 30-40 min

Byte loops move one byte per iteration. Real `memcpy` implementations move a machine word
(here `sizeof(uintptr_t)`: 8 bytes on the host, 4 on Cortex-M) per load/store pair:

```
 prologue: copy bytes until dst is word-aligned
 body:     copy whole words
 tail:     copy the remaining (< word) bytes
```

That only works directly when `src` and `dst` have the **same misalignment**
(`(dst ^ src) & (W - 1) == 0`). Otherwise aligning one leaves the other misaligned, so fall back
to bytes. (The full solution merges shifted words, which is a stretch goal.)

```c
void *fast_memcpy(void *restrict dst, const void *restrict src, size_t n);
/* Number of word-sized stores performed by the last fast_memcpy call (for the test). */
size_t fast_memcpy_words_last(void);
```

## Constraints
- Word accesses must be **aligned** (UBSan checks) and must not violate strict aliasing.
  Accessing a `char` buffer through a `uintptr_t *` normally does. GCC and Clang offer
  `__attribute__((may_alias))` on a typedef for exactly this purpose. That's what libc
  implementations use.
- Never touch a byte outside `[dst, dst + n)` or read outside `[src, src + n)`. The test uses
  guard bytes, exact-size heap buffers and ASan.
- When `src`/`dst` are mutually aligned and `n >= 2 * W`, the body must use word copies.

<details><summary>Hint 1</summary>

`typedef uintptr_t __attribute__((may_alias)) word_t;` and `enum { W = sizeof(word_t) };`.
</details>
<details><summary>Hint 2</summary>

Prologue: `while (((uintptr_t)d & (W - 1)) != 0 && n > 0) { *d++ = *s++; n--; }`. After this,
`s` is aligned too, because both had the same misalignment.
</details>
<details><summary>Hint 3</summary>

Body: `while (n >= W) { *dw++ = *sw++; n -= W; words++; }`, then convert the word pointers back
to `unsigned char *` for the tail.
</details>

## Follow-ups
- How would you handle *different* misalignments? (Load aligned source words and combine
  `(a >> k) | (b << (W*8 - k))`, which is endian-dependent. Or use unaligned loads where the
  CPU supports them.)
- When is a plain byte loop faster? (Tiny `n`, and cores where the compiler already
  vectorises the loop.)
- What does `-ftree-loop-distribute-patterns` do to your byte loops, and why is that a problem
  inside a function *named* `memcpy`?
