# 07 · Interview · `realloc` that avoids copying when it can

**Type:** implement · **Time:** 30-40 min · **Part 5 of the allocator series**

```c
void *mm_realloc(void *p, size_t size);
```

Semantics, matching standard `realloc` (with the common choice for size 0):
- `p == NULL`: behaves like `mm_malloc(size)`.
- `size == 0`: frees `p` and returns `NULL`.
- **Shrink** (or same size): keep the block in place. If the leftover is at least 16 bytes,
  split it off as a free block and coalesce it with a free successor.
- **Grow in place**: if the next block is free and the combined size suffices, absorb it
  (splitting off any usable remainder). The address stays the same.
- Otherwise **move**: `mm_malloc` a new block, copy the old payload, free the old block.
- On failure return `NULL` and leave the original block untouched and valid.

<details><summary>Hint 1</summary>

Work in block sizes: `asize = adjust(size)` vs `csize = size_of(hdrp(bp))`.
</details>
<details><summary>Hint 2</summary>

The old payload capacity is `csize - DSIZE`. That's the most you may copy when moving.
</details>
<details><summary>Hint 3</summary>

The classic caller bug is `p = realloc(p, n);`, which leaks `p` when realloc fails. Store into a
temporary first.
</details>

## Follow-ups
- Should `realloc` also try to grow *backwards* into a free predecessor? What would it have to
  do differently? (Move the data down with `memmove`, because the regions overlap.)
- Why do coding standards for safety-critical C ban `realloc` entirely?
