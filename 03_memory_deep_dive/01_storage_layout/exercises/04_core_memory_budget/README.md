# 04 · Core · Will it fit? A flash and RAM budget

**Type:** implement · **Time:** 15 min

Release engineering on an MCU always includes the question "do we still fit, and how much
headroom is left?" Given section sizes (from `arm-none-eabi-size` or the map file) and the
part's memory, compute the budget.

```c
typedef struct {
    size_t text, rodata, data, bss;   /* section sizes in bytes */
} image_sizes_t;
typedef struct {
    size_t flash_size, ram_size;      /* bytes on the part */
    size_t stack_size, heap_size;     /* reserved by the linker script */
} mem_config_t;
typedef struct {
    size_t flash_used, ram_used;
    size_t flash_free, ram_free;      /* 0 when the region overflows */
    bool fits;
} budget_t;

budget_t compute_budget(const image_sizes_t *img, const mem_config_t *cfg);
```

## Rules
- **Flash** holds `.text`, `.rodata` *and the load image of `.data`*.
- **RAM** holds `.data`, `.bss`, the stack and the heap.
- Each section is padded up to a multiple of 4 bytes before summing, as the linker script's
  `ALIGN(4)` does.
- Sums must not wrap. Absurd sizes (near `SIZE_MAX`) mean "doesn't fit", never a small
  wrapped number.

<details><summary>Hint 1</summary>

The commonly forgotten term is `.data` counted *twice*: once in flash (initial values) and once
in RAM.
</details>
<details><summary>Hint 2</summary>

Write `static bool add_sat(size_t a, size_t b, size_t *out)` that refuses to overflow.
</details>
<details><summary>Hint 3</summary>

`align4(x) = (x + 3) & ~3`, which can itself overflow near `SIZE_MAX`.
</details>
