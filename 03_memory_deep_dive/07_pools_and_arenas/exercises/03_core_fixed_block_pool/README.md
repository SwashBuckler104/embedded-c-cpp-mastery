# 03 · Core · A fixed-block pool with an in-place free list

**Type:** implement · **Time:** 20-30 min

The workhorse of embedded memory management: N blocks of the same size, carved from a static
array at init. The free list is threaded **through the free blocks themselves**: each free
block's first bytes hold a pointer to the next free block. So there's no metadata array,
O(1) alloc and free, and zero external fragmentation.

```
 init:        head -> [B0|next]-> [B1|next]-> [B2|next]-> NULL
 alloc():     returns B0; head -> B1
 free(B0):    B0.next = head; head = B0          (LIFO: cache-warm reuse)
```

```c
typedef struct { void *free_head; size_t block_size; size_t count; size_t free_count;
                 uint8_t *start; uint8_t *end; } pool_t;
/* block_size is rounded up to a multiple of alignof(void *) and to at least
 * sizeof(void *). mem must be aligned to alignof(void *). Returns false if not even one
 * block fits. */
bool   pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size);
void  *pool_alloc(pool_t *p);            /* NULL when exhausted */
void   pool_free(pool_t *p, void *blk);  /* NULL is a no-op */
size_t pool_free_count(const pool_t *p);
```

## Constraints
- No heap, no per-block header, O(1) alloc and free.
- Read and write the in-block `next` pointer with `memcpy`: the block is just bytes.

<details><summary>Hint 1</summary>

Round the block size: `bs = max(block_size, sizeof(void *))`, then up to a multiple of
`alignof(void *)`. The block count is `mem_size / bs`.
</details>
<details><summary>Hint 2</summary>

Init: link block `i` to block `i + 1` and the last one to `NULL`.
</details>
<details><summary>Hint 3</summary>

Alloc: `blk = head; memcpy(&head, blk, sizeof head);`. Free: `memcpy(blk, &head, sizeof head); head = blk;`.
</details>

## Follow-ups
- Why is a pool deterministic while a heap isn't? What's the cost? (Internal fragmentation, since
  every allocation takes a full block.)
- How do you choose the block count? (The worst-case number of objects alive at once: from a
  queue depth, the number of sockets, and so on. Add a high-water counter and log it.)
- FreeRTOS has no generic pool. How would you give each message queue its own pool?
