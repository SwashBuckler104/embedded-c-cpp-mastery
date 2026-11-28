# 07 · Interview · A word-at-a-time `memmove`

**Type:** implement · **Time:** 30-40 min

The whiteboard version usually goes: "Write `memmove`. Now make it fast. Now handle overlap in
both directions." Combine exercises 03 and 04: choose the direction, and in **both** directions
use aligned word copies when `src` and `dst` are mutually aligned.

```c
void *fast_memmove(void *dst, const void *src, size_t n);
size_t fast_memmove_words_last(void);   /* word stores in the last call (for the test) */
```

## Constraints
- Same rules as exercise 04: aligned `may_alias` word accesses, no byte outside the ranges, and
  a word body whenever mutually aligned and `n >= 2 * W`.
- Backward copy: the prologue aligns the **end** pointers, the body walks down, and the tail
  finishes at the start.

<details><summary>Hint 1</summary>

Forward is exercise 04 unchanged. Backward: `d += n; s += n;`, then copy bytes while
`(uintptr_t)d & (W - 1)` is non-zero.
</details>
<details><summary>Hint 2</summary>

Backward body: `while (n >= W) { dw--; sw--; *dw = *sw; n -= W; }`.
</details>
<details><summary>Hint 3</summary>

With an overlap shift smaller than `W` (say `dst = src + 3`), is a word-wise backward copy still
correct? Each word store happens after the word load that reads the same or higher addresses,
so yes. Convince yourself with a diagram. The test checks every shift from -20 to +20.
</details>

## Follow-ups
- What does glibc do for huge copies? (Non-temporal stores, `rep movsb` on CPUs with fast-string
  support.) What about on Cortex-M with DMA available?
- When is a call to `memmove` slower than an inline loop? (Small fixed sizes. Compilers inline
  those.)
