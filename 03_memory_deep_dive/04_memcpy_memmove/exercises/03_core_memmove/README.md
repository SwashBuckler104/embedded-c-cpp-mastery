# 03 · Core · `memmove`: overlap-safe copying

**Type:** implement · **Time:** 15-20 min

```c
void *my_memmove(void *dst, const void *src, size_t n);   /* any overlap; returns dst */
```

## Constraints
- No temporary buffer and no heap: O(1) extra memory.
- Choose the copy direction so no byte is overwritten before it's read.
- The test checks every overlap shift from -40 to +40 against libc `memmove`.

<details><summary>Hint 1</summary>

If `dst` is *below* `src`, a forward copy is safe. If `dst` is *above* `src` and the ranges
overlap, copy backwards, starting from the last byte.
</details>
<details><summary>Hint 2</summary>

Comparing `dst < src` with `<` is only defined in C when both point into the same object.
Converting both to `uintptr_t` and comparing gives an implementation-defined result, which is
correct on every flat-address-space machine. That's what real libcs do.
</details>
<details><summary>Hint 3</summary>

Backwards: `d += n; s += n; while (n--) *--d = *--s;`.
</details>

## Follow-ups
- Why can't `memcpy` simply be implemented as `memmove`? (It can: that's legal. The reverse
  isn't. `memcpy` exists so the library can skip the direction check.)
- When are the two ranges disjoint even though `dst > src`? (`dst >= src + n`.) Is it worth
  special-casing?
