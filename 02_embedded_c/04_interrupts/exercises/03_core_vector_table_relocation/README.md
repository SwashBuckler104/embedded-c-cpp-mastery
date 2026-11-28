# 03 · Core · Relocate the vector table to RAM

**Type:** implement · **Time:** 25-30 min

Bootloaders and firmware that installs interrupt handlers at run time copy the vector table from
flash into RAM and point `SCB->VTOR` at the copy. VTOR has an alignment rule: the table must be
aligned to its size **rounded up to the next power of two**, with a minimum of 128 bytes (32
words). A table of 98 entries (392 bytes) therefore needs 512-byte alignment. A misaligned table
silently makes the core fetch handlers from the wrong address.

```c
typedef void (*vector_t)(void);

uint32_t vtor_alignment(uint32_t num_vectors);           /* bytes: power of two, >= 128 */

/* Copy num_vectors entries from flash_table into the RAM area [ram, ram + ram_bytes). Picks the
 * first suitably aligned address in the area, returns it (or NULL if there's no room). */
vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors,
                                void *ram, size_t ram_bytes);

/* Install a handler for device interrupt irqn (CMSIS numbering: exception = irqn + 16).
 * Returns false for irqn < -14 or beyond the table, or for -15 (Reset), which can't be
 * replaced at run time. */
bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler);
```

Entry 0 is the initial stack pointer (stored as a pointer-sized value), entry 1 is Reset, entries
2-15 are the system exceptions, and entry 16 + n is device IRQ n.

**Expected complexity:** O(num_vectors).

<details><summary>Hint 1</summary>

Next power of two of `x`: start at 128 and double while it's below `x * sizeof(vector_t)`. (On a
real Cortex-M a vector is 4 bytes. This host version uses `sizeof(vector_t)`, so it works with
8-byte pointers too.)
</details>
<details><summary>Hint 2</summary>

Align up: `uintptr_t a = ((uintptr_t)ram + align - 1) & ~(uintptr_t)(align - 1);`, then check that
`a + table_bytes` still fits in the area.
</details>
<details><summary>Hint 3</summary>

`irqn` -15 is Reset (index 1). Valid indices to set are 2 (`irqn` -14, NMI) up to
`num_vectors - 1`.
</details>
