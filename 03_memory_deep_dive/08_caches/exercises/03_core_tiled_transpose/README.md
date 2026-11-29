# 03 · Core · A cache-friendly matrix transpose

**Type:** implement · **Time:** 30 min

Transposing a matrix reads one matrix along rows and writes the other along columns. Whichever
way you loop, one side strides through memory a whole row at a time, touching one element per
cache line before moving on, and in a small cache those lines are evicted before their
neighbours are used. Image rotation, camera-to-display copies and many linear-algebra kernels
have the same shape.

Write the transpose so it works on **tiles** small enough that all the lines of a source tile
and a destination tile fit in the cache together:

```c
/* dst[j][i] = src[i][j] for an n x n int32 matrix, n a multiple of 8 and at most 64.
 * Every element access must go through mem_read and mem_write (provided by the test). */
void transpose(int32_t *dst, const int32_t *src, size_t n);

int32_t mem_read(const int32_t *p);
void mem_write(int32_t *p, int32_t v);
```

The test's `mem_read` and `mem_write` count misses in a model of a 4 KiB direct-mapped cache with
32-byte lines (eight `int32_t` per line). The straightforward double loop takes 4608 misses for
n = 64. The test requires at most 1280.

```sh
ctest --preset debug -L exercise -R tiled_transpose --output-on-failure
```

<details><summary>Hint 1</summary>

Loop over tiles `(bi, bj)` in steps of `B`, and inside each tile over `i` and `j`. Within a tile
both matrices are touched `B` lines at a time.
</details>
<details><summary>Hint 2</summary>

Pick `B` so each tile row is exactly one cache line: 32 bytes / 4 bytes = 8. Then each source line
and each destination line is loaded once per tile, and a tile pair needs 16 lines, far less than
the cache's 128.
</details>
