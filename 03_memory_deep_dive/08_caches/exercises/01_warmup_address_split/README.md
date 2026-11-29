# 01 · Warm-up · Where does an address go in the cache?

**Type:** implement · **Time:** 15 min

A cache of `size` bytes with `line`-byte lines and `ways` lines per set has
`sets = size / (line * ways)`. An address splits into three fields:

```
 | tag (the rest) | set index: log2(sets) bits | offset in line: log2(line) bits |
```

Two addresses compete for the same set if their set indices are equal, which happens every
`size / ways` bytes. A Cortex-M7 data cache is typically 16 KiB, 4-way, with 32-byte lines: 128
sets, so addresses 4 KiB apart share a set.

```c
typedef struct { uint32_t size, line, ways; } cache_cfg_t;
typedef struct { uint32_t offset, set; uint64_t tag; } cache_addr_t;

/* Fill the geometry. False if size, line or ways is 0 or not a power of two, line < 4, or the
 * cache would have less than one set. */
bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits, unsigned *index_bits);

/* Split an address (cfg already validated). */
cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr);

/* Bytes between consecutive addresses that map to the same set: size / ways. */
uint32_t cache_alias_stride(cache_cfg_t cfg);
```

```sh
ctest --preset debug -L exercise -R address_split --output-on-failure
```

<details><summary>Hint 1</summary>

`offset = addr % line`, `set = (addr / line) % sets`, `tag = addr / line / sets`. With powers of
two those are masks and shifts.
</details>
