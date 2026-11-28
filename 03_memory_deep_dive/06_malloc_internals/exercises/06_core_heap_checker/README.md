# 06 · Core · A heap consistency checker

**Type:** implement · **Time:** 30 min · **Part 4 of the allocator series**

Allocator bugs corrupt memory far from where they happen. Every serious allocator has a
**checker** that walks the heap and validates every invariant. You run it after each operation
in debug builds, or from a test. Implement `mm_check` for the coalescing allocator.

```c
bool mm_check(void);   /* true iff the heap is consistent */
```

## Invariants to verify
1. The prologue header and footer are intact (`size 8 | alloc`).
2. Every block's header equals its footer.
3. Block sizes are multiples of 8 and at least 16. Tag bits 1-2 are zero.
4. Every payload is 8-byte aligned.
5. No two consecutive blocks are both free (coalescing never missed one).
6. The walk ends at the epilogue (`size 0 | alloc`), which sits exactly in the last word of the
   region. No block may extend past it.

Layout reminder: for a payload pointer `bp`, the header is at `bp - 4` and the footer at
`bp + size - 8`.

<details><summary>Hint 1</summary>

Walk with the same loop as `find_fit`, but check bounds *before* trusting a size. A corrupted
size can send `next_bp` anywhere.
</details>
<details><summary>Hint 2</summary>

Remember whether the previous block was free.
</details>
<details><summary>Hint 3</summary>

Validate `sz <= s_heap_hi - WSIZE - h` before reading the footer, so you never read outside the
heap.
</details>

## Follow-ups
- What *can't* this checker detect? (A write into an allocated payload that stays within bounds,
  or a double free that happens to leave the tags consistent.)
- How do real allocators detect double free and buffer overruns? (Canaries/red zones around
  payloads, magic numbers in free blocks, glibc's `malloc_check`.)
