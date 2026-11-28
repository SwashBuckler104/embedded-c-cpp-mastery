# 02 · Core · Write the reset handler's memory initialisation

**Type:** implement · **Time:** 15-20 min

Before `main()` runs on an MCU, the startup code must copy `.data`'s initial values from
flash to RAM and zero `.bss`. Implement that, against simulated memory regions passed in as
pointers. On the target, the linker script symbols `_sidata`, `_sdata`, `_edata`, `_sbss` and
`_ebss` would be passed in.

```c
/* Copy words [data_start, data_end) from load_addr; zero words [bss_start, bss_end).
 * Any region may be empty (start == end). All pointers are 4-byte aligned. */
void crt_init_memory(const uint32_t *load_addr, uint32_t *data_start, uint32_t *data_end,
                     uint32_t *bss_start, uint32_t *bss_end);
```

## Constraints
- Word-at-a-time loops, no `memcpy`/`memset`. On a real target, think about whether library
  code may run before `.data` and `.bss` exist.
- Don't write a single word outside the two regions (the test checks the guard words around
  them).

<details><summary>Hint 1</summary>

`for (uint32_t *d = data_start; d < data_end; ) *d++ = *src++;`
</details>
<details><summary>Hint 2</summary>

Use `<` rather than `!=` for the loop condition. If the linker script ever produces an odd
size, `!=` would run off the end of RAM.
</details>
<details><summary>Hint 3</summary>

GCC may turn your loops into `memcpy`/`memset` calls (`-ftree-loop-distribute-patterns`).
That's harmless here because newlib's versions don't need initialised data, but it's a classic
startup-code surprise. `-fno-builtin` or `-ffreestanding` prevents it.
</details>

## Follow-ups
- Why doesn't `.bss` take any flash? What does `arm-none-eabi-size` report for it?
- What else does a real reset handler do before `main` (FPU enable, clock setup, C++ static
  constructors through `__libc_init_array`, copying `.ramfunc` code to RAM)?
- How would you make a region survive a software reset? (A `.noinit` section, see exercise 06.)
