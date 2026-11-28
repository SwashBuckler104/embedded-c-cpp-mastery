# 02 · Warm-up · From request to block size

**Type:** implement · **Time:** 10 min · **Allocator series, part 0**

`malloc(n)` never uses exactly `n` bytes. With a 4-byte header, a 4-byte footer, 8-byte payload
alignment and a 16-byte minimum block, compute the block an allocator really carves out, and
the bytes lost inside it (**internal fragmentation**).

```c
/* payload + 8 bytes of tags, rounded up to a multiple of 8, at least 16.
 * 0 for request == 0 or when the computation would overflow. */
size_t block_size_for(size_t request);
/* block_size_for(request) - request; 0 for request == 0 or overflow. */
size_t internal_fragmentation(size_t request);
```

| request | block | lost |
|---|---|---|
| 1 | 16 | 15 |
| 8 | 16 | 8 |
| 9 | 24 | 15 |
| 100 | 112 | 12 |

<details><summary>Hint 1</summary>

`(request + 8 + 7) & ~7` rounds up after adding the overhead.
</details>
<details><summary>Hint 2</summary>

Check `request > SIZE_MAX - 15` before adding.
</details>
<details><summary>Hint 3</summary>

What's the worst-case percentage lost for small requests? Why do size-class allocators
(`07_pools_and_arenas`) accept it?
</details>
