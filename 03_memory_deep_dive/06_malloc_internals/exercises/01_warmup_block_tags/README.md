# 01 · Warm-up · Pack and unpack block tags

**Type:** implement · **Time:** 5-10 min · **Allocator series, part 0**

Allocators keep a small tag in front of every block. Because block sizes are always multiples of
8, the low 3 bits of the size are always zero, so they're free to hold flags. Bit 0 says
"allocated".

```
 31                                   3  2  1  0
 [            block size (bytes)       | 0 | 0 | a ]     a = 1: allocated
```

```c
uint32_t tag_pack(size_t size, bool alloc);  /* size is a multiple of 8 and < 2^32 */
size_t   tag_size(uint32_t tag);
bool     tag_alloc(uint32_t tag);
```

<details><summary>Hint 1</summary>

Pack: `(uint32_t)size | (alloc ? 1u : 0u)`.
</details>
<details><summary>Hint 2</summary>

Size: clear the low three bits with `& ~7u`.
</details>
<details><summary>Hint 3</summary>

Why not store the flag in a separate byte? (It would break payload alignment, or cost 8 bytes
per block after padding.)
</details>
