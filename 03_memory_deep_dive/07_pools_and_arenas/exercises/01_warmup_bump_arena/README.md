# 01 · Warm-up · A bump arena

**Type:** implement · **Time:** 10-15 min

The simplest deterministic allocator: a region, an offset, and "align the offset, then add the
size". There's no individual free, only a reset.

```c
typedef struct { uint8_t *base; size_t cap; size_t used; } arena_t;
void  arena_init(arena_t *a, void *mem, size_t cap);
/* align: power of two. NULL (and no change) if it doesn't fit. size 0 returns a valid
 * aligned pointer and consumes only the padding. */
void *arena_alloc(arena_t *a, size_t size, size_t align);
void  arena_reset(arena_t *a);
size_t arena_remaining(const arena_t *a);
```

## Constraints
- Align the **address**, not just the offset, because `base` may itself be unaligned.
- No overflow when `size` is huge: check against the remaining space, never compute `used + size`
  first.

<details><summary>Hint 1</summary>

`pad = (0 - (uintptr_t)(base + used)) & (align - 1)` bytes bring the next address to alignment.
</details>
<details><summary>Hint 2</summary>

It fits iff `pad <= cap - used` **and** `size <= cap - used - pad`.
</details>
<details><summary>Hint 3</summary>

On failure leave `used` unchanged, so a later, smaller request can still succeed.
</details>
