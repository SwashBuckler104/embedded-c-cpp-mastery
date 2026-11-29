# 02 · Warm-up · Predict the output: count the cache misses

**Type:** predict the output · **Time:** 15 min

Each pattern below runs through a model of a 4 KiB data cache with 32-byte lines and LRU
replacement (the same model as [examples/locality_model.c](../../examples/locality_model.c)),
starting empty. The program prints the number of misses for each. Addresses are byte offsets
from a 4 KiB-aligned base.

```c
/* direct-mapped unless stated */
1: read bytes 0..4095 once
2: read bytes 0..4095 twice
3: read bytes 0..8191 twice
4: read one byte per line: 0, 32, 64, ..., 4064
5: read bytes 0..8191 twice, 2-way set associative
6: for i in 0..1023: read x[i], then y[i]; int32 arrays, y starts 8192 bytes after x; 2-way
7: the same as 6, direct-mapped
8: read a 32 x 32 int32 matrix (4 KiB) column by column
```

Write the eight numbers in [`answer.txt`](answer.txt), one per line.

```sh
ctest --preset debug -L exercise -R predict_misses --output-on-failure
```

<details><summary>Hint 1</summary>

A miss loads a whole line; the next 31 bytes of it are hits. A pattern that fits in the cache
misses once per line, however many times you repeat it.
</details>
<details><summary>Hint 2</summary>

Pattern 3 is twice the cache size, read in order. With LRU, by the time you come back to the
start, it has been evicted, and so has everything after it. Associativity doesn't help a
sequential scan larger than the cache.
</details>
<details><summary>Hint 3</summary>

Pattern 6: x[i] and y[i] are 8 KiB apart, so they map to the same set. Two ways hold both. One
way doesn't.
</details>
