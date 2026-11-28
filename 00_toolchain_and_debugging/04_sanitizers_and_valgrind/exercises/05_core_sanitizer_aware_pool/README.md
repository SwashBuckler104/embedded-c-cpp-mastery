# 05 · Core · Make a fixed-block pool visible to the sanitizers

**Type:** implement · **Time:** 30-40 min

Embedded code allocates from static pools, not `malloc`, and that blinds ASan: the whole pool
is one valid global array, so a use after `pool_free`, an overflow into the neighbouring block,
or a double free all go unreported. Build a pool that cooperates with the tools, with three
layers of defence that work together:

1. **ASan poisoning** (under ASan builds): free blocks and the redzones between blocks are
   poisoned. `POOL_POISON`/`POOL_UNPOISON` in [`api.h`](api.h) do nothing in other builds.
2. **Fill patterns** (every build): newly allocated blocks are filled with `0xCD`, and freed
   blocks with `0xDD`, so stale reads and uninitialised use show up as recognisable garbage.
3. **Checks**: freeing a pointer that isn't the start of a block from this pool, or a block that
   isn't allocated (a double free), is refused and counted, and never corrupts the pool.

```c
#define POOL_BLOCK_SIZE 24      /* usable bytes per block */
#define POOL_REDZONE    8       /* poisoned gap after each block */
#define POOL_BLOCKS     6

void   pool_init(pool_t *p);
void  *pool_alloc(pool_t *p);            /* NULL when empty; fills with 0xCD */
bool   pool_free(pool_t *p, void *blk);  /* false, and bad_frees++, for invalid or double frees */
size_t pool_available(const pool_t *p);
```

The `pool_t` layout is in [`api.h`](api.h): a `_Alignas(8)` byte arena of
`POOL_BLOCKS * (POOL_BLOCK_SIZE + POOL_REDZONE)` bytes, an `allocated` flag per block, and the
`bad_frees` counter. Block `i` starts at `arena + i * (POOL_BLOCK_SIZE + POOL_REDZONE)`.

## Constraints
- No heap. O(POOL_BLOCKS) per call is fine.
- Never touch user bytes of a block after poisoning it (ASan would rightly report the pool
  itself). Fill first, then poison.
- Under ASan, the test checks `__asan_address_is_poisoned` on free blocks, redzones and live
  blocks.

<details><summary>Hint 1</summary>

`pool_init`: clear the flags, then unpoison the whole arena (it may be a re-initialisation, and
writing into poisoned memory is exactly what ASan reports), fill it with `0xDD`, and poison it.
</details>
<details><summary>Hint 2</summary>

To validate a pointer in `pool_free`: compute `off = (uint8_t *)blk - p->arena` only after checking
that `blk` lies inside the arena (compare as `uintptr_t`), then require `off % stride == 0`.
</details>
<details><summary>Hint 3</summary>

`pool_alloc`: find a free block, mark it, `POOL_UNPOISON(block, POOL_BLOCK_SIZE)` (only the usable
part, so the redzone stays poisoned), then `memset(block, 0xCD, POOL_BLOCK_SIZE)`.
</details>
