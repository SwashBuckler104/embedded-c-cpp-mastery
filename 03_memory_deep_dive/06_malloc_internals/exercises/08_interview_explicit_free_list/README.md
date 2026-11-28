# 08 · Interview · An explicit free list

**Type:** implement · **Time:** 45-60 min · **Part 6 of the allocator series**

The implicit list scans *every* block, allocated or not, on each `malloc`. Make the free blocks
form their own **doubly linked list**, threaded through their unused payloads, so allocation
only visits free blocks. This is the structure behind many production allocators, and a common
"design an allocator" interview deep dive.

```
 free block:  [hdr | next* | prev* | ...unused... | ftr]      (allocated blocks unchanged)
 s_free_head -> B3 <-> B7 <-> B1 -> NULL      (LIFO: freed blocks go to the front)
```

```c
size_t mm_free_list_length(void);   /* walk the list */
size_t mm_free_block_count(void);   /* walk the heap (given): must always match */
```

## What changes from part 2 ([`exercise.c`](exercise.c) starts as part 2's solution)
- `MIN_BLOCK` becomes 24 on a 64-bit host: header (4) + two pointers (16) + footer (4).
- `mm_init` puts the initial block on the list.
- `find_fit` walks the list (first fit in list order).
- `place` removes the block from the list and inserts any split remainder.
- `coalesce` removes merged neighbours from the list and inserts the result.
- Store pointers inside the heap with `memcpy`, like the tags.

<details><summary>Hint 1</summary>

Write `list_insert(bp)` (push front) and `list_remove(bp)` (unlink, fixing the head when
`prev == NULL`) first, and test them on paper.
</details>
<details><summary>Hint 2</summary>

In `coalesce`, remove each free neighbour from the list *before* you overwrite its tags, then
insert the merged block once.
</details>
<details><summary>Hint 3</summary>

The test checks `mm_free_list_length() == mm_free_block_count()` after every operation of a
random workload. Any missed insert or remove shows up immediately.
</details>

## Follow-ups
- LIFO vs address-ordered insertion: which fragments less, and which is O(1)?
- Segregated lists (one list per size class): what does that buy, and how does it relate to the
  slab and pool allocators in `07_pools_and_arenas`?
- How would you make this thread-safe, or usable from both an ISR and a task?
