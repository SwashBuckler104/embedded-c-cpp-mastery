# 04 · Core · An MPU guard region below a stack

**Type:** implement · **Time:** 30 min

A stack overflow on an MCU silently overwrites whatever lies below the stack: `.bss`, the heap,
another task's stack. With a Memory Protection Unit, a small **no-access region** at the bottom of
each stack turns the overflow into an immediate MemManage fault at the instruction that crossed
it. (ARMv8-M cores have `MSPLIM`/`PSPLIM` stack-limit registers that do this without an MPU
region.)

An ARMv7-M MPU region (Cortex-M3/M4/M7) is configured by two registers:

```
 RBAR:  ADDR[31:5] | VALID[4] | REGION[3:0]      ADDR: base, aligned to the region size
                                                 VALID=1: use REGION from this write
 RASR:  XN[28] | AP[26:24] | TEX,S,C,B[21:16] | SRD[15:8] | SIZE[5:1] | ENABLE[0]
        region size = 2^(SIZE+1) bytes, 32 bytes minimum (SIZE = 4)
        AP = 000: no access at any privilege; XN = 1: never execute
```

Constraint: the region size is a power of two (at least 32), and its base is aligned to its size.

```c
/* Configure MPU region `region` (0..7) as a no-access, execute-never guard of guard_size bytes
 * at the lowest guard_size-aligned address inside the stack [stack_lo, stack_lo + stack_size).
 * TEX/S/C/B and SRD are 0. *usable_lo is the first byte above the guard. Returns false (outputs
 * untouched) for a bad size or region number, or if the guard doesn't fit with at least one byte
 * of stack left above it. */
bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
               uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo);

/* The region size encoded in a RASR value, or 0 if SIZE is below the minimum. */
uint64_t mpu_rasr_size(uint32_t rasr);
```

```sh
ctest --preset debug -L exercise -R mpu_stack_guard --output-on-failure
```

<details><summary>Hint 1</summary>

Power of two: `x != 0 && (x & (x - 1)) == 0`. Align up: `(a + size - 1) & ~(size - 1)`, computed
in 64 bits so it can't wrap past 4 GiB.
</details>
<details><summary>Hint 2</summary>

SIZE is `log2(guard_size) - 1`: count how many times you can shift right before reaching 1.
</details>
<details><summary>Hint 3</summary>

The guard sits at the bottom because the stack grows down: an overflow walks into it from above.
Size it for the largest single frame that could jump over it (a big local array), not just 32
bytes.
</details>
