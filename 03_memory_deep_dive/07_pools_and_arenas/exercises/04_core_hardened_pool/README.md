# 04 · Core · A pool that catches double frees and foreign pointers

**Type:** implement · **Time:** 25-35 min

The in-place free list from exercise 03 is fast but trusting: freeing a block twice links it
into the list twice, and freeing a pointer from elsewhere corrupts the list. Safety-oriented
firmware wants a pool that **detects and reports** misuse. Track ownership in a bitmap, and
poison freed blocks to make use-after-free visible.

```c
typedef enum {
    POOL_OK, POOL_ERR_NULL, POOL_ERR_FOREIGN, POOL_ERR_MISALIGNED, POOL_ERR_DOUBLE_FREE
} pool_status_t;
#define HPOOL_MAX_BLOCKS 64u
#define HPOOL_POISON 0xDDu
typedef struct { uint8_t *start; size_t block_size; size_t count; uint64_t used; } hpool_t;

bool          hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size); /* count = min(mem/bs, 64) */
void         *hpool_alloc(hpool_t *p);                 /* lowest free block, O(1) with a bit scan */
pool_status_t hpool_free(hpool_t *p, void *blk);       /* validates, then poisons the block */
size_t        hpool_in_use(const hpool_t *p);
```

## Rules
- `hpool_free` checks, in order: `NULL`, outside `[start, start + count * bs)` (foreign), not
  on a block boundary (misaligned), and not currently allocated (double free). On any error,
  change nothing.
- On success, fill the block with `HPOOL_POISON` and clear its bit.
- `hpool_alloc` returns the lowest-index free block. `__builtin_ctzll(~used)` finds it in O(1)
  (check for the all-used case first: `ctz(0)` is undefined).

<details><summary>Hint 1</summary>

Index = `(blk - start) / block_size`. Misaligned when `(blk - start) % block_size != 0`. Compare
addresses as `uintptr_t`, because `blk` may point outside the pool.
</details>
<details><summary>Hint 2</summary>

Mask off bits at or above `count` when looking for a free block: build
`valid = (count == 64) ? ~0ull : ((1ull << count) - 1)`.
</details>
<details><summary>Hint 3</summary>

Report errors through the return value and let the caller decide. On a device: count them,
log once, and possibly fault into a safe state.
</details>

## Follow-ups
- What's the cost versus exercise 03? (8 bytes of bitmap, a bit scan, and a `memset` per free.)
- How do you detect writes *after* free? (Check the poison pattern when re-allocating, as debug
  heaps do.)
