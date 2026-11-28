# 05 · Core · A slab allocator with size classes

**Type:** implement · **Time:** 30-40 min

One pool per **size class** gives `malloc`-like flexibility with pool determinism: a 20-byte
request is served from the 32-byte class. Internal fragmentation is bounded (less than 2× for
power-of-two classes), external fragmentation is zero, and every operation is O(1). The Linux
kernel's kmalloc caches and many RTOS "partition" allocators work this way.

```
 classes:   16 B x n0 | 32 B x n1 | 64 B x n2 | 128 B x n3      carved from one region
 alloc(20) -> 32-byte class (or the next larger class with a free block)
 free(p)   -> which class? decided by the address range p falls in
```

```c
#define SLAB_CLASSES 4   /* block sizes 16, 32, 64, 128 */
typedef struct { void *head; uint8_t *start; uint8_t *end; size_t block_size; size_t free_count; } slab_class_t;
typedef struct { slab_class_t cls[SLAB_CLASSES]; } slab_t;

/* counts[i] blocks for class i. false if they don't fit in mem_size or mem is not 16-aligned. */
bool   slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]);
void  *slab_alloc(slab_t *s, size_t size);   /* NULL for 0, > 128, or nothing free */
bool   slab_free(slab_t *s, void *p);        /* false if p belongs to no class (or is misaligned) */
size_t slab_free_count(const slab_t *s, unsigned cls);
```

## Rules
- Pick the smallest class that fits. If it's exhausted, fall back to the next larger class.
- Each class is an in-place free list (exercise 03), laid out back to back from `mem`.

<details><summary>Hint 1</summary>

Write `init_class`, `class_alloc` and `class_free` for one class, then loop over the classes.
</details>
<details><summary>Hint 2</summary>

`slab_free`: find the class whose `[start, end)` contains `p`, and check
`(p - start) % block_size == 0`.
</details>
<details><summary>Hint 3</summary>

Laying the classes out back to back from a 16-aligned base keeps every block 16-aligned,
because each class occupies a multiple of 16 bytes.
</details>

## Follow-ups
- How would you pick the class counts for a real system? (Measure the high-water mark per class
  under worst-case load. Exercise 04's counters help.)
- What if one class runs dry while another sits idle? (Fallback, as here, or rebalancing at
  init.)
