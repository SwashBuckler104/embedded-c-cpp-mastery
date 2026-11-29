# 02 · Warm-up · Memory types: the MPU attribute bits

**Type:** implement · **Time:** 15-20 min

Whether the core may reorder, merge, buffer or cache accesses to an address depends on its
**memory type**, set by the MPU (or the default memory map when the MPU is off). Peripherals are
Device memory: accesses aren't cached or speculated, and stay in order. RAM and flash are Normal
memory: cacheable, and accesses may be reordered, which is what barriers are for.

On ARMv7-M the type is encoded in the RASR fields TEX[21:19], S[18], C[17] and B[16]:

| Memory type | TEX | C | B | Shareable bit S |
|---|---|---|---|---|
| Strongly-ordered | 000 | 0 | 0 | ignored (always shareable) |
| Device (shareable) | 000 | 0 | 1 | ignored (always shareable) |
| Normal, write-through, no write-allocate | 000 | 1 | 0 | as requested |
| Normal, write-back, no write-allocate | 000 | 1 | 1 | as requested |
| Normal, non-cacheable | 001 | 0 | 0 | as requested |
| Normal, write-back, read- and write-allocate | 001 | 1 | 1 | as requested |

```c
typedef enum { MEM_STRONGLY_ORDERED, MEM_DEVICE, MEM_NORMAL_WT, MEM_NORMAL_WB,
               MEM_NORMAL_NONCACHEABLE, MEM_NORMAL_WBWA } mem_type_t;

/* The TEX/S/C/B bits in RASR position (other bits 0). S is 0 for the two types that ignore it. */
uint32_t mpu_type_bits(mem_type_t type, bool shareable);

/* Decode RASR's TEX/C/B into a type; false if the combination isn't in the table. *shareable is
 * true for the always-shareable types, otherwise the S bit. */
bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable);
```

```sh
ctest --preset debug -L exercise -R mpu_memory_types --output-on-failure
```

<details><summary>Hint 1</summary>

Build the value from the table: `tex << 19 | s << 18 | c << 17 | b << 16`. For decoding, extract
the three fields and match them against the same table.
</details>
<details><summary>Hint 2</summary>

A DMA buffer on a Cortex-M7 is often put in a Normal, non-cacheable region: no cache maintenance
needed, and normal (fast, reorderable) accesses otherwise. That's why the type matters for
[08 Caches](../../../08_caches/lesson.md) as well.
</details>
