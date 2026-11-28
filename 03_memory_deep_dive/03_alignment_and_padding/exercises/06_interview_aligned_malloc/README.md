# 06 · Interview · `aligned_malloc` and `aligned_free` on top of `malloc`

**Type:** implement · **Time:** 25-30 min

A classic: "`malloc` only guarantees alignment suitable for any basic type. Write
`aligned_malloc(size, align)` for DMA buffers that need 64-byte alignment, and the matching
`aligned_free`." The trick is to over-allocate, round up, and remember the original pointer
just before the block you return.

```
 malloc() returns raw:
 raw                                          aligned (multiple of align)
 |<-- slack -->|<- void* raw stored here ->|<--------- size bytes ---------->|
               ^ aligned - sizeof(void *)  ^ returned to the caller
```

```c
/* align: power of two (any, including 1). Returns NULL for align 0 or not a power
 * of two, size 0, or allocation failure / size overflow. */
void *aligned_malloc(size_t size, size_t align);
void  aligned_free(void *p);          /* NULL is a no-op */
```

## Constraints
- Use `malloc`/`free` only (no `aligned_alloc`, `posix_memalign`, `memalign`).
- The stored pointer must itself be correctly aligned for a `void *` store, or written with
  `memcpy`.
- No leaks: the test runs under ASan with leak detection.

<details><summary>Hint 1</summary>

Allocate `size + align - 1 + sizeof(void *)` bytes. Check that sum for overflow.
</details>
<details><summary>Hint 2</summary>

`aligned = (raw + sizeof(void *) + align - 1) & ~(align - 1)`, computed on `uintptr_t`. There
are always at least `sizeof(void *)` bytes before `aligned`.
</details>
<details><summary>Hint 3</summary>

Store with `memcpy((char *)aligned - sizeof(void *), &raw, sizeof raw)`, so the store works even
when `align < alignof(void *)`. Read it back the same way in `aligned_free`.
</details>

## Follow-ups
- What is the worst-case memory overhead? How would you reduce it for small alignments?
- How do `aligned_alloc` (C11) and `posix_memalign` differ in their requirements?
- Why must the caller never pass an `aligned_malloc` pointer to plain `free`?
