# 05 · Core · Placement policy: first fit vs best fit

**Type:** implement · **Time:** 20 min · **Part 3 of the allocator series**

The allocator from part 2 uses **first fit**. Replace `find_fit` with **best fit**: choose the
*smallest* free block that is large enough, and stop early on an exact fit. The test builds a
heap where first fit splits a large hole for a small request and then can't satisfy a later
large request, while best fit can.

```
 free list (address order):  [ 64-byte hole ] ... [ 32-byte hole ]
 request 24 (block 32):  first fit -> splits the 64   best fit -> takes the 32
 request 56 (block 64):  first fit -> FAILS           best fit -> takes the 64
```

<details><summary>Hint 1</summary>

Track `best` and `best_size` while walking all blocks.
</details>
<details><summary>Hint 2</summary>

An exact match can't be beaten, so break out immediately.
</details>
<details><summary>Hint 3</summary>

Best fit's cost is a full scan on every allocation. Segregated free lists (one list per size
class) give near-best-fit placement in close to O(1). That's how dlmalloc, TLSF and FreeRTOS
heap_4's size-ordered variants are designed.
</details>

## Follow-ups
- Name a workload where best fit fragments *worse* than first fit (it tends to leave tiny,
  unusable slivers).
- What does **TLSF** (Two-Level Segregated Fit) guarantee, and why do real-time systems like it?
  (O(1) malloc and free with bounded fragmentation, using two bitmaps and `CLZ`.)
