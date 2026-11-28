# 04 · Core · Immediate coalescing with boundary tags

**Type:** implement · **Time:** 30-40 min · **Part 2 of the allocator series**

Part 1's allocator never merges free neighbours. After a few alloc/free cycles the heap is
full of small holes, and a large request fails even though plenty of memory is free in total.
That's **external fragmentation**. Fix it: when a block is freed, merge it with a free
predecessor and/or successor. Everything else is given.

```
 case 1: [alloc][FREE][alloc]   nothing to merge
 case 2: [alloc][FREE][free ]   merge with next
 case 3: [free ][FREE][alloc]   merge with previous
 case 4: [free ][FREE][free ]   merge all three
```

The **footer** (boundary tag) is what makes looking backwards O(1). The previous block's
footer is the word just before this block's header, and it holds that block's size and
allocation bit.

```c
static uint8_t *coalesce(uint8_t *bp);   /* TODO: returns the merged block */
```

<details><summary>Hint 1</summary>

`prev_alloc = alloc_of(bp - DSIZE)` reads the previous footer.
`next_alloc = alloc_of(hdrp(next_bp(bp)))`.
</details>
<details><summary>Hint 2</summary>

The prologue and epilogue are allocated, so the edges of the heap never need special cases.
</details>
<details><summary>Hint 3</summary>

Compute the total size first, move `bp` to the previous block if merging backwards, then write
a single header/footer pair with `set_block(bp, size, false)`. Stale tags left inside the merged
block are harmless.
</details>

## Follow-ups
- *Deferred* coalescing (merge only when an allocation fails): when is it better?
- Internal vs external fragmentation: which does splitting cause, and which does coalescing fix?
- Allocated blocks don't strictly need footers. How would you drop them? (Keep a
  "previous block allocated" bit in the next header.)
