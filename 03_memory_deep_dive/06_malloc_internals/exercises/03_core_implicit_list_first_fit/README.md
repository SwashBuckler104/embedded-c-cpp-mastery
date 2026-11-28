# 03 · Core · An implicit-free-list allocator (first fit)

**Type:** implement · **Time:** 40-60 min · **Part 1 of the allocator series**

Write the core of a `malloc` that manages a fixed byte array, the way an embedded C library or
a custom allocator does. Blocks carry a 4-byte **header** and **footer** (`size | alloc bit`),
and payloads are 8-byte aligned. The helpers for reading and writing tags and moving between
blocks are given in [`exercise.c`](exercise.c). You write the policy.

```
 | pad | prologue hdr | prologue ftr | hdr | payload ... | ftr | hdr | ... | epilogue hdr |
                                       ^ bp (8-aligned) = what mm_malloc returns
```

```c
bool mm_init(void *mem, size_t len);   /* given */
void *mm_malloc(size_t size);          /* TODO: first fit + split */
void mm_free(void *p);                 /* TODO: mark free (no coalescing in this part) */
size_t mm_largest_free(void);          /* given */
```

## Rules
- Block size = `adjust(size)`: payload + 8 bytes of tags, rounded up to 8, minimum 16.
- **First fit:** scan from the first block and take the first free block with `size >= asize`.
- **Split:** if the remainder is at least 16 bytes, cut it off as a new free block.
- `mm_malloc(0)` returns `NULL`, and so does a request that can't be satisfied.

**Expected complexity:** `mm_malloc` O(number of blocks), `mm_free` O(1).

<details><summary>Hint 1</summary>

`find_fit` walks `for (bp = s_first_bp; size_of(hdrp(bp)) > 0; bp = next_bp(bp))`. The
epilogue's size 0 stops the walk.
</details>
<details><summary>Hint 2</summary>

`place(bp, asize)`: if `csize - asize >= MIN_BLOCK`, write the allocated block with
`set_block(bp, asize, true)` and the remainder with `set_block(next_bp(bp), csize - asize, false)`.
</details>
<details><summary>Hint 3</summary>

`mm_free`: `set_block(bp, size_of(hdrp(bp)), false)`. Without coalescing, the heap fragments
quickly. That's part 2.
</details>
